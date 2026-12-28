#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cartes/Capacite.hpp"
#include "cartes/Cout.hpp"
#include "cartes/CoutAChoisir.hpp"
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
    std::vector<Effet> effets; // Effet de la capacité
    std::vector<ExigenceDeCible> cibles;  // cibles exigées par effets
    std::vector<CoutAChoisir> coutsAChoisir; // « as an additional cost »
    std::vector<Mode> modes; // Engineered Might
    std::vector<std::shared_ptr<const Capacite>> capacites;
    std::vector<std::string> lignesNonLues; // lignes mal parsees

    std::string nom;                       
    std::string nomAffiche, typeAffiche, texteAffiche, image;
};
