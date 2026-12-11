#include "actions/ActiverCapacite.hpp"

#include "ReglesREGLES.hh"

ActiverCapacite::ActiverCapacite(int objet, int capacite, int x, std::vector<Cible> cibles)
    : objet_(objet), capacite_(capacite), x_(x), cibles_(cibles) {}

void ActiverCapacite::demander(int joueur, REGLES& store) const {
    for (int rang = 0; rang < cibles_.size(); rang++) {
        store.demande_cible(joueur, rang, cibles_[rang].joueur ? 1 : 0, cibles_[rang].id);
    }
    store.demande_activer(joueur, objet_, capacite_, x_);
}
