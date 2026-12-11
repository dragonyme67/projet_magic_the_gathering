#pragma once

#include "actions/Action.hpp"

class LancerSort : public Action {
public:
    LancerSort(int objet, int x, int mode);
    void demander(int joueur, REGLES& store) const override;
private:
    int objet_;
    int x_;
    int mode_;
};
