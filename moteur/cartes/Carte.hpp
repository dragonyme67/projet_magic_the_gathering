#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cartes/Capacite.hpp"
#include "cartes/Cout.hpp"
#include "cartes/Effet.hpp"
#include "cartes/ExigenceDeCible.hpp"
#include "cartes/Mode.hpp"

struct Carte {
    int numero = 0;                   
    std::vector<int> types;
    std::vector<int> motsCles;
    int force = 0;                         
    int endurance = 0;
    int loyaute = 0;
    Cout cout;
    std::vector<Effet> effets;              // éphémère ou rituel
    std::vector<ExigenceDeCible> cibles;    // cibles exigées par effets, dans l'ordre
    std::vector<Mode> modes;                // sort modal : un seul mode choisi au lancement
    std::vector<std::shared_ptr<const Capacite>> capacites;
    std::vector<std::string> lignesNonLues; // texte oracle que le moteur ne sait pas lire

    // affichage seulement
    std::string nom;                       
    std::string nomAffiche, typeAffiche, texteAffiche, image;
};
