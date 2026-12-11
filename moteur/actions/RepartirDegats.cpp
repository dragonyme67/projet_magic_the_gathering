#include "actions/RepartirDegats.hpp"

#include "ReglesREGLES.hh"

RepartirDegats::RepartirDegats(int attaquant, std::map<int, int> degatsParBloqueur)
    : attaquant_(attaquant), degatsParBloqueur_(degatsParBloqueur) {}

void RepartirDegats::demander(int joueur, REGLES& store) const {
    for (const std::pair<const int, int>& part : degatsParBloqueur_) {
        store.demande_repartition(joueur, attaquant_, part.first, part.second);
    }
    store.fin_repartition(joueur, attaquant_);
}
