#include "actions/TesterCible.hpp"

#include "ReglesREGLES.hh"

TesterCible::TesterCible(int objet, int mode, int rang, Cible cible, int capacite)
    : objet_(objet), mode_(mode), capacite_(capacite), rang_(rang), cible_(cible) {}

void TesterCible::demander(int joueur, REGLES& store) const {
    store.demande_tester_cible(joueur, objet_, mode_, capacite_, rang_, cible_.joueur ? 1 : 0, cible_.id);
}
