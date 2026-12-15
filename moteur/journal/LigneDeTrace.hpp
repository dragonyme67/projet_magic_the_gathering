#pragma once

#include <string>

struct LigneDeTrace {
    int evenement = 0;      // premier événement ajouté après cette ligne
    int genre = 0;
    std::string regle;      // vide hors trace_regle
    std::string faits;
};
