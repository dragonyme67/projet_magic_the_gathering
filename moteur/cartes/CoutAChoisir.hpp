#pragma once

#include "cartes/ExigenceDeCible.hpp"
#include "codes/Couts.hpp"

// « sacrifice an artifact », « discard two cards »
struct CoutAChoisir {
    int genre = cout_sacrifier;
    int nombre = 1;                         // nombre_x : autant que de cibles
    ExigenceDeCible filtre;
};
