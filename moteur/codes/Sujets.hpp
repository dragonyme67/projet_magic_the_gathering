// à qui s'applique un effet ; contrôleur exigé d'une cible
#pragma once

const int sujet_controleur = 0;             // joueur qui contrôle sort ou capacité
const int sujet_source = 1;                 // objet du sort ou de la capacité
const int sujet_cible = 2;                  // cible de rang Effet::cible
const int sujet_adversaires = 3;
const int sujet_chaque_creature = 4;
const int sujet_tes_creatures = 5;
const int sujet_creatures_adverses = 6;

const int controle_tous = 0;
const int controle_toi = 1;
const int controle_adversaire = 2;
