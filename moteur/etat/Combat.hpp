#pragma once

#include <vector>

struct Attaque {
    int attaquant = 0;
    int joueur = 0;                         // joueur attaqué
    std::vector<int> bloqueurs;             // gardés s'ils quittent le jeu : attaquant reste bloqué
};
