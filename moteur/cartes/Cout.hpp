#pragma once

#include <string>
#include <vector>

#include "codes/Couleurs.hpp"

struct Cout {
    int generique = 0;
    std::vector<int> couleurs = std::vector<int>(nombre_de_couleurs, 0);   // indice : code couleur
    int x = 0;                              // nombre de {X}
};

Cout lireCout(const std::string& texte);
void ajouterSymbole(Cout& cout, const std::string& symbole);
bool estUnNombre(const std::string& texte);
