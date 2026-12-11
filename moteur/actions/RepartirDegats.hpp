#pragma once

#include <map>

#include "actions/Action.hpp"

class RepartirDegats : public Action {
public:
    RepartirDegats(int attaquant, std::map<int, int> degatsParBloqueur);
    void demander(int joueur, REGLES& store) const override;
private:
    int attaquant_;
    std::map<int, int> degatsParBloqueur_;
};
