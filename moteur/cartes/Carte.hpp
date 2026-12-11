#pragma once

#include <string>
#include <vector>

#include "cartes/Cout.hpp"

struct Carte {
    int numero = 0;                   
    std::vector<int> types;
    std::vector<int> motsCles;
    int force = 0;                         
    int endurance = 0;
    int loyaute = 0;
    Cout cout;

    // affichage seulement
    std::string nom;                       
    std::string nomAffiche, typeAffiche, texteAffiche, image;
};
