#pragma once

#include <map>
#include <string>

namespace magic {

struct Evenement {
    int id = 0;
    int cause = -1;  // id de l'événement cause, -1 = action du joueur
    std::string source = "moteur";  // qui l'a écrit : moteur, arbitre
    std::string type;               // ce qui s'est passé (piocher, deplacer…)
    std::string regle;              // pourquoi : sert à choisir le gabarit
    std::map<std::string, int> parametres;
    std::string cr;     // numéro de règle officielle, indicatif
    std::string texte;  // généré par l'Explicateur
};

}
