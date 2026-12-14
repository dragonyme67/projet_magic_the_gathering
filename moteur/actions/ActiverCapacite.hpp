#pragma once

#include <vector>

#include "actions/Action.hpp"
#include "etat/Cible.hpp"

class ActiverCapacite : public Action {
public:
    ActiverCapacite(int objet, int capacite, int x = 0, std::vector<Cible> cibles = {});
    void demander(int joueur, REGLES& store) const override;
private:
    int objet_;
    int capacite_;
    int x_;
    std::vector<Cible> cibles_;
};
