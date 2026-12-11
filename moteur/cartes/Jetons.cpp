#include "cartes/Jetons.hpp"

#include <set>

#include "cartes/Chargement.hpp"

std::vector<std::shared_ptr<const Carte>> lireJetons(const std::string& fichierBase) {
    sqlite3* base = nullptr;
    sqlite3_stmt* requete = nullptr;
    std::vector<LigneDeDeck> lignes;
    std::set<std::string> noms;
    sqlite3_open_v2(fichierBase.c_str(), &base, SQLITE_OPEN_READONLY, nullptr);
    sqlite3_prepare_v2(base,
                       "SELECT id, nom FROM Cartes WHERE code_set = 'tkld' AND langue = 'en' AND ligne_type LIKE 'Token%' AND force <> '*'"
                       " ORDER BY CAST(numero_collection AS INTEGER)",
                       -1, &requete, nullptr);
    while (sqlite3_step(requete) == SQLITE_ROW) {
        if (noms.insert(colonne(requete, 1)).second) {
            lignes.push_back(LigneDeDeck{colonne(requete, 0), 1});
        }
    }
    sqlite3_finalize(requete);
    sqlite3_close(base);
    return lireCartes(fichierBase, lignes);
}
