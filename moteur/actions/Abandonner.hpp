#pragma once

#include "actions/Action.hpp"

class Abandonner : public Action {
public:
    void demander(int joueur, REGLES& store) const override;
};
