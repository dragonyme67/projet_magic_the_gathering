#pragma once

#include <vector>

#include "actions/Action.hpp"
#include "actions/Lien.hpp"

class DeclarerAttaquants : public Action {
public:
    explicit DeclarerAttaquants(std::vector<Lien> attaques);   // attaquant → joueur ; vide : pas d'attaque
    void demander(int joueur, REGLES& store) const override;
private:
    std::vector<Lien> attaques_;
};
