#pragma once

#include <vector>

#include "actions/Action.hpp"

// réponse à ChoixEnAttente : valeurs prises parmi ses options
class Choisir : public Action {
public:
    explicit Choisir(std::vector<int> valeurs);
    void demander(int joueur, REGLES& store) const override;
private:
    std::vector<int> valeurs_;
};
