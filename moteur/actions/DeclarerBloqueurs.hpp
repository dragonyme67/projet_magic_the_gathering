#pragma once

#include <vector>

#include "actions/Action.hpp"
#include "actions/Lien.hpp"

class DeclarerBloqueurs : public Action {
public:
    explicit DeclarerBloqueurs(std::vector<Lien> blocages);   // bloqueur → attaquant ; vide : pas de blocage
    void demander(int joueur, REGLES& store) const override;
private:
    std::vector<Lien> blocages_;
};
