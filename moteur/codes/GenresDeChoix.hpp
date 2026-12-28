// genre d'une question posée au joueur (ChoixEnAttente)
#pragma once

const int choix_defausse = 0;
const int choix_surveillance = 1;
const int choix_oui_non = 2;
const int choix_legende = 3;
const int choix_cible = 4;
const int choix_fabrication = 5;
const int choix_objets = 6;                 // « return a permanent », « search your library »…
const int choix_cibles_libres = 7;          // cibles en nombre variable, ou sort lancé par un effet
const int choix_nouvelle_cible = 8;
const int choix_cout = 9;                   // objets sacrifiés, défaussés… pour payer
const int choix_mode = 10;                  // sort modal lancé par un effet
const int choix_a_degager = 11;             // permanents dégagés malgré une limite
const int nombre_de_genres_de_choix = 12;
