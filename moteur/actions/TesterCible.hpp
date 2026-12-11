#pragma once

#include "actions/Action.hpp"
#include "etat/Cible.hpp"

// lancée par Partie::ciblesPossibles, jamais par un joueur : acceptée si la cible convient au rang
class TesterCible : public Action {
public:
    TesterCible(int objet, int mode, int rang, Cible cible);
    void demander(int joueur, REGLES& store) const override;
private:
    int objet_;
    int mode_;
    int rang_;
    Cible cible_;
};
