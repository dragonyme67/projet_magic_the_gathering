#pragma once

#include "actions/Action.hpp"

class PasserPriorite : public Action {
public:
    void demander(int joueur, REGLES& store) const override;
};
