#pragma once

#include "actions/Action.hpp"
#include "etat/Cible.hpp"

// lancée par Partie::ciblesPossibles, jamais par un joueur : acceptée si la cible convient au rang
class TesterCible : public Action {
public:
    // capacite : -1 pour le sort lui-même
    TesterCible(int objet, int mode, int rang, Cible cible, int capacite = -1);
    void demander(int joueur, REGLES& store) const override;
private:
    int objet_;
    int mode_;
    int capacite_;
    int rang_;
    Cible cible_;
};
