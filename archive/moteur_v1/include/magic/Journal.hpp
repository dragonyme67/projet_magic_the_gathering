#pragma once

#include <vector>

#include "magic/Evenement.hpp"

namespace magic {

struct Journal {
    std::vector<Evenement> evenements;

    // renvoie l'identifiant donné à l'événement
    int noter(Evenement evenement) {
        evenement.id = evenements.size();
        evenements.push_back(evenement);
        return evenement.id;
    }
};

}
