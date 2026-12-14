#include "Decks.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>

#include <sqlite3.h>

#include "codes/Couleurs.hpp"
#include "codes/Types.hpp"
#include "editions/kaladesh/Kaladesh.hpp"
#include "textes/NomsDesCodes.hpp"

namespace fs = std::filesystem;

static const int kNomMaximum = 60;

static std::string env(const char* nom, const char* defaut) {
    const char* valeur = std::getenv(nom);
    return valeur ? valeur : defaut;
}

static std::string sansEspacesAutour(const std::string& texte) {
    const size_t debut = texte.find_first_not_of(" \t\r\n");
    if (debut == std::string::npos) return "";
    return texte.substr(debut, texte.find_last_not_of(" \t\r\n") - debut + 1);
}

static std::string minuscules(std::string texte) {
    std::transform(texte.begin(), texte.end(), texte.begin(), [](unsigned char c) { return std::tolower(c); });
    return texte;
}

// apostrophe typographique ’ → ' : la base n'a que des apostrophes droites
static std::string apostrophesDroites(std::string texte) {
    const std::string courbe = "\xe2\x80\x99";
    for (size_t position = texte.find(courbe); position != std::string::npos; position = texte.find(courbe, position)) {
        texte.replace(position, courbe.size(), "'");
    }
    return texte;
}

Decks::Decks()
    : base_(env("CARTES_DB", "../data/database.sqlite")),
      dossierFourni_(env("DECKS_DIR", "../resources")),
      dossierImporte_(env("DECKS_IMPORTES_DIR", "../data/decks")) {}

std::string Decks::chemin(const std::string& id) const {
    if (!identifiantValide(id)) return "";
    for (const std::string& dossier : {dossierImporte_, dossierFourni_}) {
        const fs::path fichier = fs::path(dossier) / (id + ".json");
        if (fs::is_regular_file(fichier)) return fichier.string();
    }
    return "";
}

std::vector<LigneDeDeck> Decks::lignes(const std::string& id) const {
    const std::string fichier = chemin(id);
    if (fichier.empty()) throw std::invalid_argument("deck inconnu : " + id);
    std::ifstream flux(fichier);
    return lireLignes(flux, id);
}

// nombre de cartes et couleurs des sorts (terrains exclus)
Json::Value Decks::resume(const std::string& id, bool importe) const {
    std::ifstream flux(chemin(id));
    Json::Value racine;
    Json::parseFromStream(Json::CharReaderBuilder(), flux, &racine, nullptr);
    Json::Value json;
    json["id"] = id;
    json["nom"] = racine.isObject() && racine["nom"].isString() ? racine["nom"].asString() : id;
    json["importe"] = importe;
    std::vector<std::shared_ptr<const Carte>> cartes = lireCartes(base_, lignes(id));
    json["nombre"] = static_cast<int>(cartes.size());
    std::vector<bool> presentes(nombre_de_couleurs, false);
    for (const std::shared_ptr<const Carte>& carte : cartes) {
        if (std::find(carte->types.begin(), carte->types.end(), type_terrain) != carte->types.end()) continue;
        for (int couleur = 0; couleur < nombre_de_couleurs; ++couleur) presentes[couleur] = presentes[couleur] || carte->cout.couleurs[couleur] > 0;
    }
    json["couleurs"] = Json::Value(Json::arrayValue);
    for (int couleur = 0; couleur < nombre_de_couleurs; ++couleur) {
        if (presentes[couleur] && couleur != couleur_incolore) json["couleurs"].append(symboleDeCouleur(couleur));
    }
    return json;
}

// fournis : deck_*.json (resources/ contient aussi les exports Scryfall) ; importés : tous les .json
Json::Value Decks::lister() const {
    Json::Value liste(Json::arrayValue);
    const std::pair<std::string, bool> dossiers[] = {{dossierFourni_, false}, {dossierImporte_, true}};
    for (const auto& [dossier, importe] : dossiers) {
        if (!fs::is_directory(dossier)) continue;
        std::vector<std::string> ids;
        for (const fs::directory_entry& entree : fs::directory_iterator(dossier)) {
            const std::string id = entree.path().stem().string();
            if (entree.path().extension() != ".json" || !identifiantValide(id)) continue;
            if (!importe && id.rfind("deck_", 0) != 0) continue;
            ids.push_back(id);
        }
        std::sort(ids.begin(), ids.end());
        for (const std::string& id : ids) {
            try {
                liste.append(resume(id, importe));
            } catch (const std::exception&) {
                // fichier illisible ou carte absente de la base : deck non proposé
            }
        }
    }
    return liste;
}

// « 4 Nom », « 4x Nom », « 4 Nom (KLD) 123 » ; arrêt à « Sideboard » ; noms cherchés dans Kaladesh, anglais puis français
bool Decks::lireListe(const std::string& contenu, std::vector<LigneDeDeck>& lignes, std::string& erreur) const {
    static const std::regex ligneDeCarte(R"(^(\d+)\s*[xX]?\s+(.+?)(\s+\([A-Za-z0-9]{2,6}\)(\s+\S+)?)?(\s+\*F\*)?$)");
    static const std::set<std::string> entetes = {"deck", "main", "maindeck", "commander", "companion"};
    sqlite3* base = nullptr;
    sqlite3_stmt* numero = nullptr;
    sqlite3_stmt* identifiant = nullptr;
    sqlite3_open_v2(base_.c_str(), &base, SQLITE_OPEN_READONLY, nullptr);
    sqlite3_prepare_v2(base,
                       "SELECT numero_collection FROM Cartes WHERE code_set = ?1 AND CAST(numero_collection AS INTEGER) <= ?2"
                       " AND (nom = ?3 COLLATE NOCASE OR nom_imprime = ?3 COLLATE NOCASE)"
                       " ORDER BY CAST(numero_collection AS INTEGER) LIMIT 1",
                       -1, &numero, nullptr);
    // ligne française d'abord : noms et images affichés en français, comme les decks fournis
    sqlite3_prepare_v2(base, "SELECT id FROM Cartes WHERE code_set = ?1 AND numero_collection = ?2 ORDER BY langue = 'fr' DESC LIMIT 1", -1,
                       &identifiant, nullptr);
    std::map<std::string, int> quantites;
    std::vector<std::string> ordre;
    std::vector<std::string> introuvables;
    std::istringstream flux(contenu);
    std::string ligne;
    while (std::getline(flux, ligne)) {
        ligne = sansEspacesAutour(apostrophesDroites(ligne));
        const std::string bas = minuscules(ligne);
        if (bas == "sideboard" || bas == "maybeboard") break;
        if (ligne.empty() || ligne.rfind("//", 0) == 0 || ligne[0] == '#' || entetes.count(bas) || bas.rfind("sb:", 0) == 0) continue;
        std::smatch morceaux;
        if (!std::regex_match(ligne, morceaux, ligneDeCarte)) {
            introuvables.push_back(ligne);
            continue;
        }
        const int quantite = std::stoi(morceaux[1].str());
        const std::string nom = morceaux[2].str();
        sqlite3_reset(numero);
        sqlite3_bind_text(numero, 1, kaladesh_code, -1, SQLITE_STATIC);
        sqlite3_bind_int(numero, 2, kaladesh_nombre_de_cartes);
        sqlite3_bind_text(numero, 3, nom.c_str(), -1, SQLITE_TRANSIENT);
        if (quantite < 1 || sqlite3_step(numero) != SQLITE_ROW) {
            introuvables.push_back(nom);
            continue;
        }
        const std::string numeroDeCollection = colonne(numero, 0);
        sqlite3_reset(identifiant);
        sqlite3_bind_text(identifiant, 1, kaladesh_code, -1, SQLITE_STATIC);
        sqlite3_bind_text(identifiant, 2, numeroDeCollection.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(identifiant);
        const std::string id = colonne(identifiant, 0);
        if (!quantites.count(id)) ordre.push_back(id);
        quantites[id] += quantite;
    }
    sqlite3_finalize(numero);
    sqlite3_finalize(identifiant);
    sqlite3_close(base);
    if (!introuvables.empty()) {
        erreur = "Cartes introuvables dans Kaladesh :";
        for (const std::string& nom : introuvables) erreur += (nom == introuvables.front() ? " " : ", ") + nom;
        erreur += ".";
        return false;
    }
    for (const std::string& id : ordre) lignes.push_back(LigneDeDeck{id, quantites[id]});
    return true;
}

// « Mon deck Bleu-Blanc » → mon_deck_bleu_blanc ; suffixe _2, _3… si le nom est déjà pris
std::string Decks::nouvelIdentifiant(const std::string& nom) const {
    static const std::map<std::string, char> accents = {
        {"à", 'a'}, {"â", 'a'}, {"ä", 'a'}, {"é", 'e'}, {"è", 'e'}, {"ê", 'e'}, {"ë", 'e'}, {"î", 'i'}, {"ï", 'i'},
        {"ô", 'o'}, {"ö", 'o'}, {"ù", 'u'}, {"û", 'u'}, {"ü", 'u'}, {"ç", 'c'}, {"œ", 'o'}, {"æ", 'a'}};
    std::string sans = minuscules(nom);
    for (const auto& [accent, lettre] : accents) {
        for (size_t position = sans.find(accent); position != std::string::npos; position = sans.find(accent, position)) {
            sans.replace(position, accent.size(), 1, lettre);
        }
    }
    std::string id;
    for (char c : sans) {
        const bool permis = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
        if (permis) id += c;
        else if (!id.empty() && id.back() != '_') id += '_';
    }
    while (!id.empty() && id.back() == '_') id.pop_back();
    if (id.empty()) id = "deck";
    id = id.substr(0, 40);
    std::string candidat = id;
    for (int suffixe = 2; !chemin(candidat).empty(); ++suffixe) candidat = id + "_" + std::to_string(suffixe);
    return candidat;
}

bool Decks::importer(const std::string& nomDonne, const std::string& contenu, Json::Value& deck, std::string& erreur) const {
    const std::string nom = sansEspacesAutour(nomDonne);
    if (nom.empty() || nom.size() > kNomMaximum) {
        erreur = "Le nom du deck doit faire de 1 à " + std::to_string(kNomMaximum) + " caractères.";
        return false;
    }
    std::vector<LigneDeDeck> lignes;
    const std::string texte = sansEspacesAutour(contenu);
    if (!texte.empty() && texte[0] == '{') {
        Json::Value racine;
        std::istringstream flux(texte);
        if (!Json::parseFromStream(Json::CharReaderBuilder(), flux, &racine, nullptr) || !racine.isObject() || !racine["cartes"].isArray()) {
            erreur = "Fichier JSON attendu : {\"cartes\": [{\"id\": <id Scryfall>, \"quantite\": N}, ...]}.";
            return false;
        }
        try {
            for (const Json::Value& carte : racine["cartes"]) lignes.push_back(lireLigne(carte, nom));
            lireCartes(base_, lignes);
        } catch (const std::exception& e) {
            erreur = e.what();
            return false;
        }
    } else if (!lireListe(texte, lignes, erreur)) {
        return false;
    }
    if (lignes.empty()) {
        erreur = "Le deck ne contient aucune carte.";
        return false;
    }
    const std::string id = nouvelIdentifiant(nom);
    Json::Value fichier;
    fichier["nom"] = nom;
    fichier["cartes"] = Json::Value(Json::arrayValue);
    for (const LigneDeDeck& ligne : lignes) {
        Json::Value carte;
        carte["id"] = ligne.id;
        carte["quantite"] = ligne.quantite;
        fichier["cartes"].append(carte);
    }
    fs::create_directories(dossierImporte_);
    std::ofstream sortie(fs::path(dossierImporte_) / (id + ".json"));
    Json::StreamWriterBuilder ecriture;
    ecriture["indentation"] = "  ";
    sortie << Json::writeString(ecriture, fichier) << "\n";
    if (!sortie) {
        erreur = "Impossible d'enregistrer le deck dans " + dossierImporte_ + ".";
        return false;
    }
    sortie.close();
    deck = resume(id, true);
    return true;
}
