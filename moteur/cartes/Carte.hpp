#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cartes/Capacite.hpp"
#include "cartes/Cout.hpp"

struct Carte {
    int numero = 0;                   
    std::vector<int> types;
    std::vector<int> motsCles;
    int force = 0;                         
    int endurance = 0;
    int loyaute = 0;
    Cout cout;
    std::vector<std::shared_ptr<const Capacite>> capacites;

    // affichage seulement
    std::string nom;                       
    std::string nomAffiche, typeAffiche, texteAffiche, image;
};
