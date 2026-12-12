#pragma once

#include <map>
#include <vector>

struct Attaque {
    int attaquant = 0;
    int joueur = 0;                         // joueur attaqué, ou contrôleur du planeswalker attaqué
    std::vector<int> bloqueurs;             // gardés s'ils quittent le jeu : attaquant reste bloqué
    std::map<int, int> repartition;         // bloqueur → dégâts ; jusqu'aux dégâts de l'étape
    int planeswalker = -1;                  // planeswalker attaqué ; -1 : le joueur
};
