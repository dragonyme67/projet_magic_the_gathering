#pragma once

#include <string>
#include <vector>

#include "cartes/CapaciteActivee.hpp"

// « {2}{B}, {T}, Sacrifice an artifact »
bool lireCoutDActivation(const std::string& texte, const std::string& nom, CoutDActivation& cout);

// normalisé : « sacrifice two artifacts », « discard a card », « exile another creature card from your graveyard »
bool lireCoutAChoisir(const std::string& texte, CoutAChoisir& cout);

// « as an additional cost to cast this spell, … »
bool lireCoutSupplementaire(const std::string& ligne, std::vector<CoutAChoisir>& couts);

int lireCoutEnEnergie(const std::string& morceau);
