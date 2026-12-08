#pragma once

#include <vector>

#include "magic/Carte.hpp"

namespace magic {

enum class GenreCible { Creature, Joueur, Planeswalker, Artefact, Terrain, Permanent, Sort };

// Ce qu'un sort doit viser
struct Exigence {
    std::vector<GenreCible> genres;
    int controleur = 0;  // 0 : n'importe qui, 1 : le lanceur, 2 : un adversaire
};



int nombreDeModes(const Carte& carte);
std::vector<Exigence> lireExigences(const Carte& carte, int mode);
std::vector<Exigence> lireExigencesDeLEffet(const std::string& effet);

}
