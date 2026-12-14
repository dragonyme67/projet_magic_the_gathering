#pragma once

#include <vector>

#include "actions/Action.hpp"

class Piloter : public Action {
public:
    Piloter(int vehicule, std::vector<int> equipage);
    void demander(int joueur, REGLES& store) const override;
private:
    int vehicule_;
    std::vector<int> equipage_;
};
