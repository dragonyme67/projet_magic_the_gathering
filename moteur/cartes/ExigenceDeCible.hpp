#pragma once

#include <vector>

#include "codes/Sujets.hpp"

// conditions des cibles possibles
struct ExigenceDeCible {
    bool objet = true;  
    bool joueur = false;
    std::vector<int> types;
    int controleur = controle_tous;
    bool attaquant = false;
    bool attaquantOuBloqueur = false;
    bool engage = false;
    int motCle = -1;
    int forceMinimum = -1;
    int valeurDeManaMaximum = -1;
    bool autreQueLaSource = false;
};
