#include "actions/Choisir.hpp"

#include "ReglesREGLES.hh"

Choisir::Choisir(std::vector<int> valeurs) : valeurs_(valeurs) {}

void Choisir::demander(int joueur, REGLES& store) const {
    for (int valeur : valeurs_) {
        store.demande_reponse(joueur, valeur);
    }
    store.demande_choisir(joueur);
}
