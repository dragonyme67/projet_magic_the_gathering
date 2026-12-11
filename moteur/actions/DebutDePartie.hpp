#pragma once

#include "actions/Action.hpp"

// lancée par Partie à sa création, jamais par un joueur
class DebutDePartie : public Action {
public:
    void demander(int joueur, REGLES& store) const override;
};
