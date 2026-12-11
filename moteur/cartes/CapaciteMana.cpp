#include "cartes/CapaciteMana.hpp"

#include "ReglesREGLES.hh"

CapaciteMana::CapaciteMana(std::vector<int> couleurs) : couleurs_(couleurs) {}

void CapaciteMana::projeter(int objet, int numero, REGLES& store) const {
    for (int couleur : couleurs_) {
        store.capacite_mana(objet, numero, couleur);
    }
}

const std::vector<int>& CapaciteMana::couleurs() const {
    return couleurs_;
}
