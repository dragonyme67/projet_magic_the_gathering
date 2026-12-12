// genre d'une question posée au joueur (ChoixEnAttente)
#pragma once

const int choix_defausse = 0;               // options : cartes de la main
const int choix_surveillance = 1;           // options : cartes du dessus ; réponses mises au fond
const int choix_oui_non = 2;                // options : 0 (non), 1 (oui)
const int choix_legende = 3;                // options : légendes de même nom ; réponse gardée
const int choix_cible = 4;                  // cible d'une capacité déclenchée : objet, ou joueur J codé -1 - J
const int choix_fabrication = 5;            // options : 0 marqueurs +1/+1, 1 Servos
