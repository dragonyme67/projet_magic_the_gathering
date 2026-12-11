#include "actions/Abandonner.hpp"

#include "ReglesREGLES.hh"

void Abandonner::demander(int joueur, REGLES& store) const {
    store.demande_abandon(joueur);
}
