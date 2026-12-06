#pragma once

#include <string>
#include <vector>

#include "magic/Arbitre.hpp"

namespace magic {

// Règles écrites en C++, provisoires : chacune porte un nom, comme une règle CHR
class ArbitreBasique : public Arbitre {
public:
    Verdict valider(const Etat& etat, JoueurId joueur, const Action& action) const override;

    static std::vector<std::string> regles();
};

}
