#pragma once

#include <vector>

#include "actions/Action.hpp"
#include "etat/Cible.hpp"

class LancerSort : public Action {
public:
    // mana dépensé par couleur (indice : code couleur)
    LancerSort(int objet, int x, int mode, std::vector<int> paiement = {}, std::vector<Cible> cibles = {});
    void demander(int joueur, REGLES& store) const override;
private:
    int objet_;
    int x_;
    int mode_;
    std::vector<int> paiement_;
    std::vector<Cible> cibles_;
};
