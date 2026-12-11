#include "actions/DebutDePartie.hpp"

#include "ReglesREGLES.hh"

void DebutDePartie::demander(int joueur, REGLES& store) const {
    store.demande_debut_de_partie();
}
