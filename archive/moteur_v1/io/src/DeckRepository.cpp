#include "magic/io/DeckRepository.hpp"

#include <json/json.h>
#include <sqlite3.h>

#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace magic {

namespace {

struct Ligne {
    std::string id;
    int quantite;
};

using Base = std::unique_ptr<sqlite3, int (*)(sqlite3*)>;
using Requete = std::unique_ptr<sqlite3_stmt, int (*)(sqlite3_stmt*)>;

// "" si NULL
std::string colonne(sqlite3_stmt* requete, int numero) {
    const unsigned char* texte = sqlite3_column_text(requete, numero);
    return texte == nullptr ? "" : reinterpret_cast<const char*>(texte);
}

// jamais de chemin
bool identifiantValide(const std::string& id) {
    if (id.empty() || id.size() > 64) return false;
    for (char c : id) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
        if (!ok) return false;
    }
    return true;
}

// colonne mots_cles : tableau JSON de textes
std::vector<std::string> lireMotsCles(const std::string& json) {
    std::vector<std::string> mots;
    Json::Value tableau;
    std::istringstream flux(json);
    if (!Json::parseFromStream(Json::CharReaderBuilder(), flux, &tableau, nullptr) || !tableau.isArray()) return mots;
    for (const Json::Value& mot : tableau) {
        if (mot.isString()) mots.push_back(mot.asString());
    }
    return mots;
}

// colonnes de CARTES_SELECT, dans l'ordre
const char* const kColonnesDesCartes =
    "id, oracle_id, nom, nom_imprime, cout_mana, ligne_type, ligne_type_imprimee,"
    " texte_oracle, texte_imprime, force, endurance, image_png, mots_cles, loyaute, code_set";

Carte carteDeLaLigne(sqlite3_stmt* requete) {
    Carte carte;
    carte.id = colonne(requete, 0);
    carte.oracleId = colonne(requete, 1);
    carte.nom = colonne(requete, 2);
    carte.nomImprime = colonne(requete, 3);
    carte.coutMana = colonne(requete, 4);
    carte.ligneType = colonne(requete, 5);
    carte.ligneTypeImprimee = colonne(requete, 6);
    carte.texteOracle = colonne(requete, 7);
    carte.texteImprime = colonne(requete, 8);
    carte.force = colonne(requete, 9);
    carte.endurance = colonne(requete, 10);
    carte.image = colonne(requete, 11);
    carte.motsCles = lireMotsCles(colonne(requete, 12));
    carte.loyaute = colonne(requete, 13);
    carte.codeSet = colonne(requete, 14);
    return carte;
}

std::vector<Ligne> lireLignes(const std::string& fichier, const std::string& id) {
    std::ifstream flux(fichier);
    if (!flux) throw std::invalid_argument("Deck inconnu : " + id);

    Json::Value racine;
    std::string erreurs;
    if (!Json::parseFromStream(Json::CharReaderBuilder(), flux, &racine, &erreurs)) {
        throw std::runtime_error(fichier + " : JSON invalide : " + erreurs);
    }
    if (!racine.isObject() || !racine["cartes"].isArray()) {
        throw std::runtime_error(fichier + " : \"cartes\" doit être un tableau.");
    }

    std::vector<Ligne> lignes;
    for (const Json::Value& carte : racine["cartes"]) {
        if (!carte.isObject() || !carte["id"].isString()) {
            throw std::runtime_error(fichier + " : chaque carte doit avoir un \"id\" (texte).");
        }
        const Json::Value& quantite = carte["quantite"];
        if (!quantite.isNull() && !quantite.isInt()) {
            throw std::runtime_error(fichier + " : \"quantite\" doit être un entier.");
        }
        const int n = quantite.isNull() ? 1 : quantite.asInt();
        if (n < 1) throw std::runtime_error(fichier + " : \"quantite\" doit être >= 1.");
        lignes.push_back({carte["id"].asString(), n});
    }
    if (lignes.empty()) throw std::runtime_error(fichier + " : deck vide.");
    return lignes;
}

std::vector<Carte> lireCartes(const std::string& baseSqlite, const std::vector<Ligne>& lignes,
                              const std::string& idDeck) {
    sqlite3* brut = nullptr;
    const int code = sqlite3_open_v2(baseSqlite.c_str(), &brut, SQLITE_OPEN_READONLY, nullptr);
    Base base(brut, &sqlite3_close);
    if (code != SQLITE_OK) {
        throw std::runtime_error("Impossible d'ouvrir la base " + baseSqlite + " : " + sqlite3_errmsg(base.get()));
    }

    std::string sql = std::string("SELECT ") + kColonnesDesCartes + " FROM Cartes WHERE id IN (";
    for (size_t i = 0; i < lignes.size(); ++i) sql += (i == 0 ? "?" : ",?");
    sql += ")";

    sqlite3_stmt* brutRequete = nullptr;
    if (sqlite3_prepare_v2(base.get(), sql.c_str(), -1, &brutRequete, nullptr) != SQLITE_OK) {
        throw std::runtime_error(std::string("Lecture de la table Cartes impossible : ") + sqlite3_errmsg(base.get()));
    }
    Requete requete(brutRequete, &sqlite3_finalize);

    for (size_t i = 0; i < lignes.size(); ++i) {
        sqlite3_bind_text(requete.get(), static_cast<int>(i) + 1, lignes[i].id.c_str(), -1, SQLITE_TRANSIENT);
    }

    std::unordered_map<std::string, Carte> parId;
    int etat;
    while ((etat = sqlite3_step(requete.get())) == SQLITE_ROW) {
        const Carte carte = carteDeLaLigne(requete.get());
        parId[carte.id] = carte;
    }
    if (etat != SQLITE_DONE) {
        throw std::runtime_error(std::string("Lecture des cartes interrompue : ") + sqlite3_errmsg(base.get()));
    }

    std::vector<Carte> cartes;
    for (const Ligne& ligne : lignes) {
        auto it = parId.find(ligne.id);
        if (it == parId.end()) {
            throw std::runtime_error("Deck " + idDeck + " : carte absente de la base (id " + ligne.id + ").");
        }
        cartes.insert(cartes.end(), ligne.quantite, it->second);
    }
    return cartes;
}

// jetons et emblèmes des sets « tkld »… (layout Scryfall)
const char* const kEstUnJeton = "layout IN ('token', 'double_faced_token', 'emblem')";

// uneParOracle : une seule impression par oracle_id
std::vector<Carte> lireToutes(const std::string& baseSqlite, const std::string& filtre, const std::string& ordre, bool uneParOracle) {
    sqlite3* brut = nullptr;
    const int code = sqlite3_open_v2(baseSqlite.c_str(), &brut, SQLITE_OPEN_READONLY, nullptr);
    Base base(brut, &sqlite3_close);
    if (code != SQLITE_OK) {
        throw std::runtime_error("Impossible d'ouvrir la base " + baseSqlite + " : " + sqlite3_errmsg(base.get()));
    }

    const std::string sql = std::string("SELECT ") + kColonnesDesCartes + " FROM Cartes WHERE " + filtre + " ORDER BY " + ordre;
    sqlite3_stmt* brutRequete = nullptr;
    if (sqlite3_prepare_v2(base.get(), sql.c_str(), -1, &brutRequete, nullptr) != SQLITE_OK) {
        throw std::runtime_error(std::string("Lecture de la table Cartes impossible : ") + sqlite3_errmsg(base.get()));
    }
    Requete requete(brutRequete, &sqlite3_finalize);

    std::vector<Carte> cartes;
    std::unordered_map<std::string, bool> vues;
    while (sqlite3_step(requete.get()) == SQLITE_ROW) {
        const Carte carte = carteDeLaLigne(requete.get());
        if (uneParOracle && vues.count(carte.oracleId) > 0) continue;
        vues[carte.oracleId] = true;
        cartes.push_back(carte);
    }
    return cartes;
}

}

std::vector<Carte> DeckRepository::toutesLesCartes() {
    return lireToutes(base_, std::string("NOT (") + kEstUnJeton + ")", "nom", true);
}

std::vector<Carte> DeckRepository::jetons() {
    // toutes les illustrations : le moteur en tire une au hasard
    return lireToutes(base_, kEstUnJeton, "nom, CAST(numero_collection AS INTEGER)", false);
}

DeckRepository::DeckRepository(std::string dossierDecks, std::string baseSqlite)
    : dossier_(std::move(dossierDecks)), base_(std::move(baseSqlite)) {}

Deck DeckRepository::charger(const std::string& id, const std::string& joueur) {
    if (!identifiantValide(id)) throw std::invalid_argument("Identifiant de deck invalide : " + id);

    auto it = cache_.find(id);
    if (it == cache_.end()) {
        const std::vector<Ligne> lignes = lireLignes(dossier_ + "/" + id + ".json", id);
        it = cache_.emplace(id, lireCartes(base_, lignes, id)).first;
    }
    return Deck{joueur, it->second};
}

}
