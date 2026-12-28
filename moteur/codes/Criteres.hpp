// conditions en plus sur un objet visé, choisi ou filtré (ExigenceDeCible)
#pragma once

const int critere_zone = 0;                 // valeur : zone ; sans lui, champ de bataille
const int critere_type_requis = 1;          // valeur : type, en plus de ceux au choix
const int critere_type_interdit = 2;        // valeur : type
const int critere_pas_un_jeton = 3;
const int critere_incolore = 4;
const int critere_avec_marqueur = 5;        // marqueur +1/+1
const int critere_sans_marqueur = 6;        // aucun marqueur
const int critere_vu = 7;                   // carte regardée par l'élément en résolution
const int critere_lancable = 8;             // sort qui trouverait ses cibles
const int critere_pas_choisi = 9;
const int critere_noms_differents = 10;     // entre les cartes choisies

// rangs des filtres, à côté des rangs de cible d'une même capacité
const int rang_de_filtre = 100;             // plus rang de l'effet
const int rang_de_cout = 200;

// ce qu'on fait des objets qui passent un filtre
const int pour_viser = 0;
const int pour_proposer = 1;
const int pour_compter = 2;

const int nombre_libre = 1000;              // « any number of »
const int nombre_x = -1;                    // valeur de X du sort
const int nombre_de_sacrifices = -2;        // autant qu'on peut en payer dans le coût
