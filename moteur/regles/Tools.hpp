#pragma once

#include <string>

#include "magic/Etat.hpp"
#include "magic/Action.hpp"

struct Verdict {
    std::string regle;
};

const int kActionPiocher = static_cast<int>(magic::TypeAction::Piocher);
const int kActionJouerTerrain = static_cast<int>(magic::TypeAction::JouerTerrain);

bool bibliotheque_vide(const magic::Etat& etat, int joueur);
bool phase_principale(const magic::Etat& etat);
bool dans_la_main(const magic::Etat& etat, int joueur, int objet);
bool est_un_terrain(const magic::Etat& etat, int objet);
int terrains_joues(const magic::Etat& etat, int joueur);
void refuser(Verdict& verdict, const std::string& regle);