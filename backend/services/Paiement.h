#pragma once

#include <vector>

#include "partie/Partie.hpp"

struct Engagement {
    int objet = 0;
    int couleur = 0;
};

// terrains à engager pour que l'action (sort lancé, capacité activée) soit payable, choisis en simulant sur une copie de la partie : les règles décident.
// Un terrain à la fois, celui qui réduit le plus le mana manquant ; égalité : le moins de couleurs, puis le plus petit id.
// manque : mana qui manque encore après ces terrains (0 : payable). Refus pour une autre raison que le mana : liste vide, manque 0.
std::vector<Engagement> terrainsAEngager(const Partie& partie, int joueur, const Action& action, int& manque);
