#pragma once

#include <vector>

#include "codes/ElementsDePile.hpp"
#include "etat/Cible.hpp"


struct Retenu {
    int objet = 0;
    int role = 0;
};

struct ElementPile {
    int id = 0;                             
    int genre = element_sort;
    int source = 0;
    int controleur = 0;
    int capacite = -1;  // rang sur carte | -1 = sort
    int x = 0;
    int mode = 0;       // capacité déclenchée : cause, objet ou nombre
    std::vector<Cible> cibles;
    std::vector<Retenu> retenus;            // cartes regardées ou choisies pendant la résolution
    int nombreRetenu = 0;                   // « this way », « that much »
};
