#pragma once

#include "actions/Action.hpp"

class ActiverMana : public Action {
public:
    ActiverMana(int objet, int couleur);    // couleur choisie parmi celles que capacité produit
    void demander(int joueur, REGLES& store) const override;
private:
    int objet_;
    int couleur_;
};
