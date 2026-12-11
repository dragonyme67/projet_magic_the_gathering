#include "actions/ActiverMana.hpp"

#include "ReglesREGLES.hh"

ActiverMana::ActiverMana(int objet, int couleur) : objet_(objet), couleur_(couleur) {}

void ActiverMana::demander(int joueur, REGLES& store) const {
    store.demande_activer_mana(joueur, objet_, couleur_);
}
