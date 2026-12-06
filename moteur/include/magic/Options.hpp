#pragma once

namespace magic {

// Réglages d'une partie. Par défaut : pas de mulligan et le joueur 0 commence (parties de test, console rapide)
struct Options {
    bool modeBac = false;   // actions de bac à sable permises
    bool mulligan = false;  // mulligan de Londres avant le premier tour
    int mainInitiale = 7;
    int premierJoueur = 0;  // -1 : tirage au sort (pile ou face selon la graine)

    // tirage au sort du premier joueur et mulligan
    static Options reglesCompletes() {
        Options options;
        options.mulligan = true;
        options.premierJoueur = -1;
        return options;
    }
};

}
