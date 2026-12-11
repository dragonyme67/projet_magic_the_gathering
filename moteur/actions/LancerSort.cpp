#include "actions/LancerSort.hpp"

#include "ReglesREGLES.hh"

LancerSort::LancerSort(int objet, int x, int mode) : objet_(objet), x_(x), mode_(mode) {}

void LancerSort::demander(int joueur, REGLES& store) const {
    store.demande_lancer_sort(joueur, objet_, x_, mode_);
}
