#pragma once

#include <vector>

struct Caracteristiques {
    int force = 0;
    int endurance = 0;
    std::vector<int> motsCles;
    bool malDInvocation = false;
    std::vector<int> types;                 // imprimés et donnés
};
