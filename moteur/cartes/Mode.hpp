#pragma once

#include <vector>

#include "cartes/Effet.hpp"
#include "cartes/ExigenceDeCible.hpp"


struct Mode {
    std::vector<Effet> effets;
    std::vector<ExigenceDeCible> cibles;
};
