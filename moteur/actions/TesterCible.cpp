#include "actions/TesterCible.hpp"

#include "ReglesREGLES.hh"

TesterCible::TesterCible(int objet, int rang, Cible cible) : objet_(objet), rang_(rang), cible_(cible) {}

void TesterCible::demander(int joueur, REGLES& store) const {
    store.demande_tester_cible(joueur, objet_, rang_, cible_.joueur ? 1 : 0, cible_.id);
}
