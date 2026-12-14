#pragma once

#include <vector>

#include "actions/Action.hpp"


class Choisir : public Action {
public:
    explicit Choisir(std::vector<int> valeurs);
    void demander(int joueur, REGLES& store) const override;
private:
    std::vector<int> valeurs_;
};
