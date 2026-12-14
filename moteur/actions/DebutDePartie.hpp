#pragma once

#include "actions/Action.hpp"



class DebutDePartie : public Action {
public:
    void demander(int joueur, REGLES& store) const override;
};
