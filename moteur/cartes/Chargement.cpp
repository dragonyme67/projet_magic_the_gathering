#include "cartes/Chargement.hpp"

#include <sstream>
#include <stdexcept>

#include "cartes/LectureCapacites.hpp"
#include "cartes/Traduction.hpp"

// image : celle de l'impression anglaise (scans français de Kaladesh en basse résolution chez Scryfall)
static const std::string requeteCarte =
    "SELECT numero_collection, nom, nom_imprime, ligne_type, ligne_type_imprimee, texte_oracle, texte_imprime,"
    " cout_mana, force, endurance, loyaute, mots_cles,"
    " COALESCE((SELECT en.image_png FROM Cartes en WHERE en.code_set = c.code_set"
    " AND en.numero_collection = c.numero_collection AND en.langue = 'en'), image_png)"
    " FROM Cartes c WHERE c.id = ?";

bool identifiantValide(const std::string &id)
{
    if (id.empty() || id.size() > 64)
    {
        return false;
    }
    for (char c : id)
    {
        bool permis = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
        if (!permis)
        {
            return false;
        }
    }
    return true;
}

LigneDeDeck lireLigne(const Json::Value &carte, const std::string &id)
{
    if (!carte.isObject() || !carte["id"].isString())
    {
        throw std::runtime_error("deck " + id + " : chaque carte doit avoir un \"id\" texte");
    }
    LigneDeDeck ligne;
    ligne.id = carte["id"].asString();
    if (!carte["quantite"].isNull())
    {
        if (!carte["quantite"].isInt() || carte["quantite"].asInt() < 1)
        {
            throw std::runtime_error("deck " + id + " : \"quantite\" doit être un entier >= 1");
        }
        ligne.quantite = carte["quantite"].asInt();
    }
    return ligne;
}

std::vector<LigneDeDeck> lireLignes(std::ifstream &flux, const std::string &id)
{
    Json::Value racine;
    std::string erreurs;
    if (!Json::parseFromStream(Json::CharReaderBuilder(), flux, &racine, &erreurs))
    {
        throw std::runtime_error("deck " + id + " : JSON invalide : " + erreurs);
    }
    if (!racine.isObject() || !racine["cartes"].isArray())
    {
        throw std::runtime_error("deck " + id + " : \"cartes\" doit être un tableau");
    }
    std::vector<LigneDeDeck> lignes;
    for (const Json::Value &carte : racine["cartes"])
    {
        lignes.push_back(lireLigne(carte, id));
    }
    if (lignes.empty())
    {
        throw std::runtime_error("deck " + id + " : vide");
    }
    return lignes;
}


std::vector<std::string> lireListe(const std::string &json)
{
    Json::Value tableau;
    std::istringstream flux(json);
    if (!Json::parseFromStream(Json::CharReaderBuilder(), flux, &tableau, nullptr) || !tableau.isArray())
    {
        throw std::runtime_error("mots_cles invalide : " + json);
    }
    std::vector<std::string> textes;
    for (const Json::Value &texte : tableau)
    {
        textes.push_back(texte.asString());
    }
    return textes;
}


std::string colonne(sqlite3_stmt *requete, int numero)
{
    const unsigned char *texte = sqlite3_column_text(requete, numero);
    if (texte == nullptr)
    {
        return "";
    }
    return reinterpret_cast<const char *>(texte);
}


int entier(const std::string &texte)
{
    if (texte.empty() || texte == "*")
    {
        return 0;
    }
    return std::stoi(texte);
}

// texte imprimé (langue du deck) s'il existe, sinon anglais
std::string affiche(const std::string &imprime, const std::string &anglais)
{
    return imprime.empty() ? anglais : imprime;
}

// colonnes dans ordre de requeteCarte
Carte carteDeLaLigne(sqlite3_stmt *requete)
{
    Carte carte;
    carte.numero = entier(colonne(requete, 0));
    carte.nom = colonne(requete, 1);
    carte.nomAffiche = affiche(colonne(requete, 2), carte.nom);
    carte.types = typesDeLaLigne(colonne(requete, 3));
    carte.typeAffiche = affiche(colonne(requete, 4), colonne(requete, 3));
    carte.texteAffiche = affiche(colonne(requete, 6), colonne(requete, 5));
    carte.cout = lireCout(colonne(requete, 7));
    carte.force = entier(colonne(requete, 8));
    carte.endurance = entier(colonne(requete, 9));
    carte.loyaute = entier(colonne(requete, 10));
    carte.motsCles = codesDesMotsCles(lireListe(colonne(requete, 11)));
    lireTexte(carte, colonne(requete, 5));
    carte.image = colonne(requete, 12);
    return carte;
}

std::shared_ptr<const Carte> lireCarte(sqlite3_stmt *requete, const std::string &id)
{
    sqlite3_reset(requete);
    sqlite3_bind_text(requete, 1, id.c_str(), -1, SQLITE_TRANSIENT);
    if (sqlite3_step(requete) != SQLITE_ROW)
    {
        throw std::runtime_error("carte absente de la base : " + id);
    }
    return std::make_shared<const Carte>(carteDeLaLigne(requete));
}

std::vector<std::shared_ptr<const Carte>> lireCartes(const std::string &fichierBase, const std::vector<LigneDeDeck> &lignes)
{
    sqlite3 *base = nullptr;
    sqlite3_stmt *requete = nullptr;
    std::vector<std::shared_ptr<const Carte>> cartes;
    std::string erreur;
    if (sqlite3_open_v2(fichierBase.c_str(), &base, SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK || sqlite3_prepare_v2(base, requeteCarte.c_str(), -1, &requete, nullptr) != SQLITE_OK)
    {
        erreur = "base " + fichierBase + " illisible : " + sqlite3_errmsg(base);
    }
    else
    {
        try
        {
            for (const LigneDeDeck &ligne : lignes)
            {
                std::shared_ptr<const Carte> carte = lireCarte(requete, ligne.id);
                for (int i = 0; i < ligne.quantite; i++)
                {
                    cartes.push_back(carte);
                }
            }
        }
        catch (const std::exception &e)
        {
            erreur = e.what();
        }
    }
    sqlite3_finalize(requete);
    sqlite3_close(base);
    if (!erreur.empty())
    {
        throw std::runtime_error(erreur);
    }
    return cartes;
}

Deck chargerDeck(const std::string &fichierBase, const std::string &dossierDecks, const std::string &id, const std::string &joueur)
{
    if (!identifiantValide(id))
    {
        throw std::invalid_argument("identifiant de deck invalide : " + id);
    }
    std::ifstream flux(dossierDecks + "/" + id + ".json");
    if (!flux)
    {
        throw std::invalid_argument("deck inconnu : " + id);
    }
    return Deck{joueur, lireCartes(fichierBase, lireLignes(flux, id))};
}
