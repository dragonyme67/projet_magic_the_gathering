#pragma once

#include "codes/GenresDEffets.hpp"
#include "codes/Sujets.hpp"

// une chose que fait un sort ou une capacité, dans l'ordre du texte
struct Effet {
    int genre = effet_piocher;
    int quantite = 0;
    int sujet = sujet_controleur;
    int cible = 0;                          // rang de la cible quand sujet_cible
    int force = 0;                          // effet_bonus
    int endurance = 0;
    int valeur = -1;                        // mot-clé donné, type du jeton
    bool facultatif = false;                // « you may » : oui ou non avant l'effet
};
