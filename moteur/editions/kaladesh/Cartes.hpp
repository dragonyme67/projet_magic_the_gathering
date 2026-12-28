// cartes de Kaladesh qui ont des règles propres (regles/8x_cartes_*.chrpp), repérées par fait carte(O, Numero)
#pragma once

#include <vector>

const int carte_captured_by_the_consulate = 8;
const int carte_aetherborn_marauder = 71;
const int carte_lost_legacy = 88;
const int carte_midnight_oil = 92;
const int carte_madcap_experiment = 122;
const int carte_dovin_baan = 179;
const int carte_animation_module = 194;
const int carte_panharmonicon = 226;

// une ligne entière sans lecture, faite par une règle : test_couverture les compte comme gérées
const std::vector<int> cartes_a_regles_propres = {carte_midnight_oil, carte_panharmonicon};
