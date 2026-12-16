#pragma once

#include <string>

struct LigneDeTrace {
    int evenement = 0;      // événement auquel cette ligne mène ou dont elle découle
    int genre = 0;
    std::string regle;
    std::string faits;
};
