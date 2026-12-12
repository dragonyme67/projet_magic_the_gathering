#pragma once

#include <vector>

#include "codes/Sujets.hpp"

// « target creature you control », « any target »… ; conditions toutes exigées
struct ExigenceDeCible {
    bool objet = true;                      // un permanent convient
    bool joueur = false;                    // un joueur convient
    std::vector<int> types;                 // un de ces types ; vide : tout permanent
    int controleur = controle_tous;
    bool attaquant = false;
    bool attaquantOuBloqueur = false;
    bool engage = false;
    int motCle = -1;
    int forceMinimum = -1;
    int valeurDeManaMaximum = -1;
    bool autreQueLaSource = false;
};
