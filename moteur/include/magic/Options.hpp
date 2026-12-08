#pragma once

namespace magic {

struct Options {
    bool modeBac = false;   // actions de bac à sable permises
    bool mulligan = false;  // mulligan, pas utilisé parce que je ne connais pas
    int mainInitiale = 7;
    int premierJoueur = 0;  // -1 : tirage au sort (pile ou face selon la graine)

    
    static Options reglesCompletes() {
        Options options;
        options.mulligan = true;
        options.premierJoueur = -1;
        return options;
    }
};

}
