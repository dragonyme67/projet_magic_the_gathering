#pragma once

#include <vector>

#include "actions/Action.hpp"
#include "actions/Lien.hpp"

class DeclarerAttaquants : public Action {
public:
    // attaquant → joueur ; attaquant → planeswalker ; vides : pas d'attaque
    explicit DeclarerAttaquants(std::vector<Lien> attaques, std::vector<Lien> planeswalkers = {});
    void demander(int joueur, REGLES& store) const override;
private:
    std::vector<Lien> attaques_;
    std::vector<Lien> planeswalkers_;
};
