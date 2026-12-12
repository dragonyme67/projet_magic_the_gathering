#pragma once

#include <vector>

#include "actions/Action.hpp"

// 702.122 : Crew N, engager les créatures de l'équipage
class Piloter : public Action {
public:
    Piloter(int vehicule, std::vector<int> equipage);
    void demander(int joueur, REGLES& store) const override;
private:
    int vehicule_;
    std::vector<int> equipage_;
};
