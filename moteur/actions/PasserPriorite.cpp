#include "actions/PasserPriorite.hpp"

#include "ReglesREGLES.hh"

void PasserPriorite::demander(int joueur, REGLES& store) const {
    store.demande_passer(joueur);
}
