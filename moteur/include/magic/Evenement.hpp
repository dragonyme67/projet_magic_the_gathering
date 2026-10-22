#pragma once

#include <string>
#include <map>

namespace magic {


struct Evenement {
    int id = 0;
    int cause = -1;  // id de l'événement cause, -1 = action du joueur
    std::string regle;
    std::map<std::string, int> parametres;
    std::string texte;
};

}
