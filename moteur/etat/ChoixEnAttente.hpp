#pragma once

#include <vector>

#include "codes/GenresDeChoix.hpp"

// question posée à un joueur ; joueur -1 : aucune
struct ChoixEnAttente {
    int joueur = -1;
    int genre = choix_oui_non;
    int source = -1;
    int capacite = -1;
    int min = 0;
    int max = 0;
    std::vector<int> options;               // valeurs proposées, indice : rang
    int element = -1;                       // élément de pile dont la résolution reprend après la réponse
    int rangDEffet = 0;                     // effet où elle reprend
};
