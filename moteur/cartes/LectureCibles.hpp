#pragma once

#include <string>

#include "cartes/ExigenceDeCible.hpp"

// « target creature you control », « up to one target creature », « x target creatures »
bool lireCible(const std::string& groupe, ExigenceDeCible& exigence);

// la même chose sans « target » : « other creatures you control », « artifact card from your graveyard »
bool lireGroupe(const std::string& groupe, ExigenceDeCible& exigence);
