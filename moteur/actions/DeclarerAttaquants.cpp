#include "actions/DeclarerAttaquants.hpp"

#include "ReglesREGLES.hh"

DeclarerAttaquants::DeclarerAttaquants(std::vector<Lien> attaques, std::vector<Lien> planeswalkers) : attaques_(attaques), planeswalkers_(planeswalkers) {}

void DeclarerAttaquants::demander(int joueur, REGLES& store) const {
    for (const Lien& lien : attaques_) {
        store.demande_attaque(joueur, lien.de, lien.vers);
    }
    for (const Lien& lien : planeswalkers_) {
        store.demande_attaque_planeswalker(joueur, lien.de, lien.vers);
    }
    store.fin_attaquants(joueur);
}
