// condition d'un effet, d'un déclenchement, d'une activation ou d'une capacité passive
#pragma once

const int condition_toujours = 0;
const int condition_artefact = 1;                 // contrôler au moins tant d'artefacts
const int condition_sans_artefact = 2;
const int condition_cible_creature_artefact = 3;  // première cible
const int condition_nombre_atteint = 4;           // « this way » : nombre retenu par l'élément
const int condition_marqueur_pose = 5;            // marqueur +1/+1 mis ce tour sur un de tes permanents
const int condition_plus_grand_artefact = 6;      // artefact de plus grande valeur de mana à toi, ou à égalité
const int condition_main_vide = 7;                // main vide du joueur actif
const int condition_creature = 8;                 // permanent concerné : une créature
const int condition_valeur_moindre = 9;           // carte choisie de valeur de mana inférieure à celle de la cause
