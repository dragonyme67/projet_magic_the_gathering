#pragma once

#include <string>

struct Joueur {
    std::string nom;                        
    int vie = 20;
    int terrainsJoues = 0;
    bool aPiocheDansUneBibliothequeVide = false;
};
