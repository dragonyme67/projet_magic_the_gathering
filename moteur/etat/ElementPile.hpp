#pragma once

#include <vector>

#include "codes/ElementsDePile.hpp"
#include "etat/Cible.hpp"

// position : rang dans Etat::pile, sommet = dernier
struct ElementPile {
    int id = 0;                             // position à l'arrivée : unique tant qu'il est sur pile
    int genre = element_sort;
    int source = 0;                         // sort : objet lancé
    int controleur = 0;
    int capacite = -1;                      // rang sur carte ; -1 = sort
    int x = 0;
    int mode = 0;
    std::vector<Cible> cibles;              // indice : rang de l'exigence
};
