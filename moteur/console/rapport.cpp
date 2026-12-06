// Usage : rapport_cartes [--liste] [--verifier]  (depuis la racine du projet)
// Compte les cartes de Kaladesh que le moteur sait jouer. --verifier : code de sortie 1 si le total est faux.

#include <iostream>
#include <string>
#include <vector>

#include "magic/Couverture.hpp"
#include "magic/Script.hpp"
#include "magic/io/DeckRepository.hpp"

int main(int argc, char** argv) {
    bool liste = false;
    bool verifier = false;
    for (int i = 1; i < argc; ++i) {
        const std::string mot = argv[i];
        if (mot == "--liste") liste = true;
        else if (mot == "--verifier") verifier = true;
        else {
            std::cerr << "Argument inconnu : " << mot << '\n';
            return 2;
        }
    }

    try {
        magic::DeckRepository depot("resources", "data/database.sqlite");
        const std::vector<magic::Carte> cartes = depot.toutesLesCartes();

        std::vector<std::string> implementees;
        std::vector<std::string> partielles;
        std::vector<std::string> non;
        for (const magic::Carte& carte : cartes) {
            const magic::RapportCarte rapport = magic::evaluerCarte(carte);
            std::string ligne = carte.nom;
            for (const std::string& manque : rapport.manques) ligne += "\n      - " + manque;
            if (rapport.couverture == magic::Couverture::Implementee) implementees.push_back(ligne);
            else if (rapport.couverture == magic::Couverture::Partielle) partielles.push_back(ligne);
            else non.push_back(ligne);
        }

        std::cout << "Cartes de Kaladesh : " << cartes.size() << " (une par oracle_id)\n"
                  << "  implémentées     : " << implementees.size() << "  (jouables, tout ce qu'elles disent est géré)\n"
                  << "  partielles       : " << partielles.size() << "  (permanents jouables dont une ligne n'est pas gérée)\n"
                  << "  non implémentées : " << non.size() << "  (sorts qui se résolvent à vide, avec l'événement effet_non_implemente)\n"
                  << "  scripts écrits à la main : " << magic::Registre::noms().size() << '\n';
        if (liste) {
            std::cout << "\nPartielles :\n";
            for (const std::string& ligne : partielles) std::cout << "  " << ligne << '\n';
            std::cout << "\nNon implémentées :\n";
            for (const std::string& ligne : non) std::cout << "  " << ligne << '\n';
        }
        if (verifier && cartes.size() != 264) {
            std::cerr << "Attendu : 264 cartes.\n";
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << '\n';
        return 1;
    }
    return 0;
}
