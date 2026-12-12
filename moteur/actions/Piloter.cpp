#include "actions/Piloter.hpp"

#include "ReglesREGLES.hh"

Piloter::Piloter(int vehicule, std::vector<int> equipage) : vehicule_(vehicule), equipage_(equipage) {}

void Piloter::demander(int joueur, REGLES& store) const {
    for (int membre : equipage_) {
        store.membre_equipage(joueur, membre);
    }
    store.demande_piloter(joueur, vehicule_);
}
