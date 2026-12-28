#pragma once

#include "codes/Durees.hpp"
#include "codes/GenresDEffets.hpp"
#include "codes/Types.hpp"

struct EffetContinu {
    int genre = effet_bonus;
    int objet = 0;
    int force = 0;
    int endurance = 0;
    int motCle = -1;
    int duree = duree_fin_du_tour;
    int source = 0;
    int type = type_creature;               // effet_devenir_creature : type donné
    int joueur = -1;                        // effet_prendre_controle : à qui le rendre ; effet_prevenir_source : protégé
};
