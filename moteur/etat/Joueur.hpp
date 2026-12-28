#pragma once

#include <string>
#include <vector>

#include "codes/Couleurs.hpp"

struct Joueur {
    std::string nom;                        
    int vie = 20;
    int energie = 0;
    int terrainsJoues = 0;
    int sortsLances = 0;                    // ce tour
    bool marqueurPose = false;              // marqueur +1/+1 mis ce tour sur un de ses permanents
    std::vector<int> mana = std::vector<int>(nombre_de_couleurs, 0); 
    bool aPiocheDansUneBibliothequeVide = false;
    bool aPerdu = false;
};
