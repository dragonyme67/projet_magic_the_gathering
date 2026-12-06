#pragma once

#include <vector>

#include "magic/Carte.hpp"

namespace magic {

enum class GenreCible { Creature, Joueur, Planeswalker, Artefact, Terrain, Permanent, Sort };

// Ce qu'un sort doit viser : l'un des genres, sous le contrôle voulu
struct Exigence {
    std::vector<GenreCible> genres;
    int controleur = 0;  // 0 : n'importe qui, 1 : le lanceur, 2 : un adversaire
};

// « Choose one — • … • … » : nombre de modes (0 si le sort n'en a pas)
int nombreDeModes(const Carte& carte);

// Cibles d'un sort lu dans son texte oracle (« target creature », « any target », « Enchant creature »),
// pour le mode choisi s'il y en a. Une formule inconnue n'impose rien.
std::vector<Exigence> lireExigences(const Carte& carte, int mode);

// Cibles de l'effet d'une capacité (« Destroy target creature »)
std::vector<Exigence> lireExigencesDeLEffet(const std::string& effet);

}
