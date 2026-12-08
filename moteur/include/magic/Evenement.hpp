#pragma once

#include <map>
#include <string>

namespace magic {

    struct Evenement {
        int id = 0;
        int cause = -1;  // -1 = action du joueur
        std::string source = "moteur";
        std::string type; 
        std::string regle;             
        std::map<std::string, int> parametres;
        std::string cr;     // numéro de règle officielle
        std::string texte;  // généré par l'Explicateur
    };

}
