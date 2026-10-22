#pragma once

#include <string>
#include <vector>

#include "magic/Evenement.hpp"

namespace magic {

struct Journal {
    std::vector<Evenement> evenements;

    int noter(const std::string& regle, const std::string& texte, int cause = -1) {
        Evenement evenement;
        evenement.id = evenements.size();
        evenement.cause = cause;
        evenement.regle = regle;
        evenement.texte = texte;
        evenements.push_back(evenement);
        return evenement.id;
    }
};

}
