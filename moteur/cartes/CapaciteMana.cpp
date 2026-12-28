#include "cartes/CapaciteMana.hpp"

#include "ReglesREGLES.hh"

CapaciteMana::CapaciteMana(std::vector<int> couleurs, int energie, int generique) : couleurs_(couleurs), energie_(energie), generique_(generique) {}

void CapaciteMana::projeter(int objet, int numero, REGLES& store) const {
    for (int couleur : couleurs_) {
        store.capacite_mana(objet, numero, couleur);
    }
    if (energie_ > 0) store.cout_energie_capacite(objet, numero, energie_);
    if (generique_ > 0) store.cout_generique_capacite(objet, numero, generique_);
}

const std::vector<int>& CapaciteMana::couleurs() const {
    return couleurs_;
}
