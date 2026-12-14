#pragma once

#include <vector>

#include "partie/Partie.hpp"

struct Engagement {
    int objet = 0;
    int couleur = 0;
};

std::vector<Engagement> terrainsAEngager(const Partie& partie, int joueur, const Action& action, int& manque);
