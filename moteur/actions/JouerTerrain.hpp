#pragma once

#include "actions/Action.hpp"

class JouerTerrain : public Action {
public:
    explicit JouerTerrain(int objet);
    void demander(int joueur, REGLES& store) const override;
private:
    int objet_;
};
