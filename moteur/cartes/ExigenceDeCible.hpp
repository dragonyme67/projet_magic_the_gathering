#pragma once

#include <vector>

#include "codes/Criteres.hpp"
#include "codes/Sujets.hpp"

struct Critere {
    int genre = critere_zone;
    int valeur = 0;
};

// conditions des cibles possibles ; aussi filtre d'un groupe, d'un choix ou d'un coût
struct ExigenceDeCible {
    bool objet = true;  
    bool joueur = false;
    std::vector<int> types;
    int controleur = controle_tous;
    bool attaquant = false;
    bool attaquantOuBloqueur = false;
    bool engage = false;
    int motCle = -1;
    int forceMinimum = -1;
    int valeurDeManaMaximum = -1;
    bool autreQueLaSource = false;
    std::vector<Critere> criteres;
    int minimum = 1;
    int maximum = 1;

    bool enNombreVariable() const { return minimum != 1 || maximum != 1; }  // demandées par le moteur, après le lancement
};
