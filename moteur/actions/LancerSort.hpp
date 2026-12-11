#pragma once

#include <vector>

#include "actions/Action.hpp"

class LancerSort : public Action {
public:
    // paiement : mana dépensé par couleur (indice : code couleur) ; vide : paiement automatique
    LancerSort(int objet, int x, int mode, std::vector<int> paiement = {});
    void demander(int joueur, REGLES& store) const override;
private:
    int objet_;
    int x_;
    int mode_;
    std::vector<int> paiement_;
};
