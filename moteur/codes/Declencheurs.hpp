// événement qui déclenche une capacité (« When… », « Whenever… », « At the beginning of… ») et ce qu'il concerne
#pragma once

const int declencheur_arrivee = 0;          // quoi : quoi_soi, quoi_creature_a_toi, quoi_artefact_a_toi, quoi_terrain_a_toi
const int declencheur_attaque = 1;          // la source attaque
const int declencheur_meurt = 2;            // quoi : quoi_soi, quoi_autre_creature
const int declencheur_entretien = 3;        // début de ton entretien
const int declencheur_lancer = 4;           // tu lances un éphémère ou un rituel ; quoi_non_creature : un sort non-créature
const int declencheur_degats_joueur = 5;    // la source inflige des dégâts de combat à un joueur

const int quoi_soi = 0;
const int quoi_creature_a_toi = 1;
const int quoi_artefact_a_toi = 2;
const int quoi_terrain_a_toi = 3;
const int quoi_autre_creature = 4;
const int quoi_non_creature = 5;            // sort lancé qui n'est pas une créature (prouesse)
