#include "actions/DeclarerBloqueurs.hpp"

#include "ReglesREGLES.hh"

DeclarerBloqueurs::DeclarerBloqueurs(std::vector<Lien> blocages) : blocages_(blocages) {}

void DeclarerBloqueurs::demander(int joueur, REGLES& store) const {
    for (const Lien& lien : blocages_) {
        store.demande_blocage(joueur, lien.de, lien.vers);
    }
    store.fin_bloqueurs(joueur);
}
