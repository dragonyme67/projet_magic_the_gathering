// événement attendu par une capacité déclenchée, et ce qui doit le provoquer
#pragma once

const int declencheur_arrivee = 0;
const int declencheur_attaque = 1;
const int declencheur_meurt = 2;
const int declencheur_entretien = 3;
const int declencheur_lancer = 4;
const int declencheur_degats_joueur = 5;    // dégâts de combat infligés à un joueur
const int declencheur_bloque = 6;
const int declencheur_quitte = 7;           // quitte le champ de bataille
const int declencheur_engage = 8;           // devient engagé
const int declencheur_degage = 9;
const int declencheur_pilote = 10;          // créature qui pilote un véhicule
const int declencheur_energie = 11;         // joueur qui reçoit de l'énergie
const int declencheur_compteurs = 12;       // marqueurs +1/+1 mis sur un permanent
const int declencheur_au_cimetiere = 13;    // du champ de bataille au cimetière
const int declencheur_defausse = 14;
const int declencheur_pioche = 15;          // début de l'étape de pioche
const int declencheur_debut_combat = 16;
const int declencheur_fin = 17;             // début de l'étape de fin

const int quoi_soi = 0;
const int quoi_creature_a_toi = 1;
const int quoi_artefact_a_toi = 2;
const int quoi_terrain_a_toi = 3;
const int quoi_autre_creature = 4;
const int quoi_non_creature = 5;            // sort lancé qui n'est pas une créature (prouesse)
const int quoi_toi = 6;                     // étape de ton tour, ou ce que tu fais toi-même
const int quoi_adversaire = 7;
const int quoi_tous = 8;
const int quoi_creature_adverse = 9;
const int quoi_autre_creature_a_toi = 10;
const int quoi_ephemere_ou_rituel = 11;
const int quoi_non_creature_adverse = 12;
const int quoi_premier_sort = 13;           // ton premier sort du tour
const int quoi_artificier_a_toi = 14;
const int quoi_artefact_ou_artificier_a_toi = 15;
