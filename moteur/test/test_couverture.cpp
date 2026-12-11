#include <iostream>

#include "cartes/Chargement.hpp"
#include "test/Test.hpp"

static const std::string base = "data/database.sqlite";

// cartes de Kaladesh (1 à 264), en anglais : texte oracle
static std::vector<LigneDeDeck> cartesDuSet() {
    sqlite3* connexion = nullptr;
    sqlite3_stmt* requete = nullptr;
    std::vector<LigneDeDeck> lignes;
    sqlite3_open_v2(base.c_str(), &connexion, SQLITE_OPEN_READONLY, nullptr);
    sqlite3_prepare_v2(connexion,
                       "SELECT id FROM Cartes WHERE code_set = 'kld' AND langue = 'en' AND CAST(numero_collection AS INTEGER) <= 264"
                       " ORDER BY CAST(numero_collection AS INTEGER)",
                       -1, &requete, nullptr);
    while (sqlite3_step(requete) == SQLITE_ROW) {
        lignes.push_back(LigneDeDeck{colonne(requete, 0), 1});
    }
    sqlite3_finalize(requete);
    sqlite3_close(connexion);
    return lignes;
}

// n'échoue pas avant l'étape Fin : affiche ce qui reste
int main() {
    std::vector<std::shared_ptr<const Carte>> cartes = lireCartes(base, cartesDuSet());
    verifier(cartes.size() == 264, "264 cartes dans le set");
    int nonGerees = 0;
    for (const std::shared_ptr<const Carte>& carte : cartes) {
        if (carte->lignesNonLues.empty()) {
            continue;
        }
        nonGerees++;
        std::cout << carte->numero << " " << carte->nom << "\n";
        for (const std::string& ligne : carte->lignesNonLues) {
            std::cout << "    " << ligne << "\n";
        }
    }
    std::cout << "cartes gérées : " << cartes.size() - nonGerees << " / " << cartes.size() << "\n";
    return 0;
}
