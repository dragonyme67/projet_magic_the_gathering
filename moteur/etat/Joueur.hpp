#pragma once

#include <string>
#include <vector>

#include "codes/Couleurs.hpp"

struct Joueur {
    std::string nom;                        
    int vie = 20;
    int energie = 0;
    int terrainsJoues = 0;
    std::vector<int> mana = std::vector<int>(nombre_de_couleurs, 0);   // réserve, indice : code couleur
    bool aPiocheDansUneBibliothequeVide = false;
    bool aPerdu = false;
};
