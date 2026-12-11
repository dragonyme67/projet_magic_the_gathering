#include "actions/JouerTerrain.hpp"

#include "ReglesREGLES.hh"

JouerTerrain::JouerTerrain(int objet) : objet_(objet) {}

void JouerTerrain::demander(int joueur, REGLES& store) const {
    store.demande_jouer_terrain(joueur, objet_);
}
