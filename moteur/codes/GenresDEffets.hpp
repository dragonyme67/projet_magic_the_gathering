// ce que LectureEffets reconnaît ; quantité, force, endurance, valeur : voir Effet
#pragma once

const int effet_piocher = 0;
const int effet_gagner_vie = 1;
const int effet_perdre_vie = 2;
const int effet_gagner_energie = 3;
const int effet_infliger_degats = 4;
const int effet_detruire = 5;
const int effet_exiler = 6;
const int effet_renvoyer_en_main = 7;
const int effet_engager = 8;
const int effet_degager = 9;
const int effet_bonus = 10;                 // force, endurance jusqu'à la fin du tour
const int effet_donner_mot_cle = 11;        // valeur : mot-clé, jusqu'à la fin du tour
const int effet_compteurs = 12;             // quantité de +1/+1
const int effet_creer_jeton = 13;           // quantité, valeur : type du jeton (type_servo…)
const int effet_regard = 14;
const int effet_defausser = 15;
const int effet_prevenir_combat = 16;       // 615 : dégâts de combat aux joueurs, ce tour
const int effet_fabrication = 17;           // 702.123 : quantité de +1/+1 ou de Servos, au choix
const int effet_devenir_creature = 18;      // jusqu'à la fin du tour (véhicule piloté)
const int effet_attacher = 19;              // source attachée à la cible (équiper)
const int nombre_de_genres_d_effets = 16;
