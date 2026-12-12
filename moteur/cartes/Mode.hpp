#pragma once

#include <vector>

#include "cartes/Effet.hpp"
#include "cartes/ExigenceDeCible.hpp"

// « choose one — » : une ligne « • … » ; projeté comme capacité -2 - indice
struct Mode {
    std::vector<Effet> effets;
    std::vector<ExigenceDeCible> cibles;
};
