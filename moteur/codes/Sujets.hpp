// à qui s'applique un effet ; contrôleur exigé d'une cible
#pragma once

const int sujet_controleur = 0;             // joueur qui contrôle sort ou capacité
const int sujet_source = 1;                 // objet du sort ou de la capacité
const int sujet_cible = 2;
const int sujet_adversaires = 3;
const int sujet_chaque_creature = 4;
const int sujet_tes_creatures = 5;
const int sujet_creatures_adverses = 6;
const int sujet_groupe = 7;                 // objets qui passent le filtre de l'effet
const int sujet_retenus = 8;                // cartes choisies pendant la résolution
const int sujet_non_retenus = 9;            // cartes regardées et pas choisies
const int sujet_cause = 10;                 // objet qui a déclenché la capacité
const int sujet_porteur = 11;               // permanent enchanté ou équipé
const int sujet_controleur_de_la_cible = 12;
const int sujet_joueur_actif = 13;
const int sujet_chaque_cible = 14;          // cibles en nombre variable
const int sujet_exiles_par_la_source = 15;
const int sujet_autre_joueur = 16;          // que le joueur actif

const int controle_tous = 0;
const int controle_toi = 1;
const int controle_adversaire = 2;
