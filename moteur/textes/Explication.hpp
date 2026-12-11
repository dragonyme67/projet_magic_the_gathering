#pragma once

#include <string>
#include <vector>

#include "etat/Etat.hpp"
#include "journal/Journal.hpp"

// numéros des événements, de la cause première à l'événement
std::vector<int> chaineDesCauses(const Journal& journal, int numero);
// phrases de la chaîne, séparées par « → »
std::string explication(const Etat& etat, const Journal& journal, int numero);
