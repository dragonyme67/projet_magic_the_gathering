#pragma once

#include <string>
#include <vector>

#include "etat/Etat.hpp"
#include "journal/Evenement.hpp"

std::string cleDeLEvenement(int code);
std::string regleDeLEvenement(int code);
// nom de chaque valeur a, b, c, d utilisée ; dans l'ordre
std::vector<std::string> nomsDesValeurs(int code);
std::string phraseDeLEvenement(const Etat& etat, const Evenement& evenement);
