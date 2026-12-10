// Usage : console_moteur [graine] [--complet]  (depuis la racine du projet)
// --complet : tirage au sort du premier joueur et mulligan ; sinon Alice commence, sans mulligan

#include <ctime>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "Console.hpp"
#include "magic/Game.hpp"
#include "magic/Jetons.hpp"
#include "magic/io/DeckRepository.hpp"

int main(int argc, char** argv) {
    try {
        magic::DeckRepository decks("resources", "data/database.sqlite");
        magic::Jetons::enregistrer(decks.jetons());
        magic::Game jeu(std::vector<magic::Deck>{decks.charger("deck_1", "Alice"), decks.charger("deck_2", "Bob"),});

        bool complet = false;
        bool graineDonnee = false;
        unsigned graine = 0;
        for (int i = 1; i < argc; ++i) {
            const std::string mot = argv[i];
            if (mot == "--complet") {
                complet = true;
                continue;
            }
            char reste;
            std::istringstream flux(mot);
            if (!(flux >> graine) || (flux >> reste)) {
                std::cerr << "Argument invalide : " << mot << " (une graine entière ou --complet)\n";
                return 1;
            }
            graineDonnee = true;
        }
        if (!graineDonnee) graine = static_cast<unsigned>(std::time(nullptr));
        jeu.lancer(graine, complet ? magic::Options::reglesCompletes() : magic::Options());

        Console console(jeu);
        console.run();
    } catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << '\n';
        return 1;
    }
    return 0;
}
