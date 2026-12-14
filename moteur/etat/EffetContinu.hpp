#pragma once

#include "codes/Durees.hpp"
#include "codes/GenresDEffets.hpp"

struct EffetContinu {
    int genre = effet_bonus;
    int objet = 0;
    int force = 0;
    int endurance = 0;
    int motCle = -1;
    int duree = duree_fin_du_tour;
    int source = 0;
};
