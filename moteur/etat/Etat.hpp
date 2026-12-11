#pragma once

#include <vector>

#include "etat/Joueur.hpp"
#include "etat/Objet.hpp"

struct Etat {
    std::vector<Joueur> joueurs;
    std::vector<Objet> objets;              
    int tour = 1;

    std::vector<int> dans(int joueur, int zone) const;
};
