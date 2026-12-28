#pragma once

#include <vector>

#include "cartes/ExigenceDeCible.hpp"
#include "codes/Conditions.hpp"
#include "codes/Durees.hpp"
#include "codes/GenresDEffets.hpp"
#include "codes/Quantites.hpp"
#include "codes/Sujets.hpp"

// une chose que fait un sort ou une capacité
struct Effet {
    int genre = effet_piocher;
    int quantite = 0;
    int sujet = sujet_controleur;
    int cible = 0;
    int force = 0; // effet_bonus
    int endurance = 0;
    int valeur = -1; // mot-clé donné, type du jeton
    bool facultatif = false; // « you may » 
    bool siFait = false; // "If you do"
    bool sinon = false;                     // « if you don't », « unless »
    int decideur = sujet_controleur;        // à qui s'adresse le « may »
    int condition = condition_toujours;
    int nombreDeCondition = 0;
    int quantiteDe = quantite_fixe;         // calculée à la résolution, ajoutée à quantite
    int duree = duree_fin_du_tour;
    std::vector<ExigenceDeCible> filtre;    // sujet_groupe, effet_choisir : un seul élément
};
