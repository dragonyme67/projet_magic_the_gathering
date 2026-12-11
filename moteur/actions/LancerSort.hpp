#pragma once

#include <vector>

#include "actions/Action.hpp"
#include "etat/Cible.hpp"

class LancerSort : public Action {
public:
    // paiement : mana dépensé par couleur (indice : code couleur) ; vide : paiement automatique
    // cibles : dans l'ordre des exigences de la carte
    LancerSort(int objet, int x, int mode, std::vector<int> paiement = {}, std::vector<Cible> cibles = {});
    void demander(int joueur, REGLES& store) const override;
private:
    int objet_;
    int x_;
    int mode_;
    std::vector<int> paiement_;
    std::vector<Cible> cibles_;
};
