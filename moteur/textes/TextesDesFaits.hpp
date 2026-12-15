#pragma once

#include <map>
#include <string>
#include <vector>

#include "etat/Etat.hpp"

// contrainte → sens de chaque argument ; une contrainte absente reste en chiffres
const std::map<std::string, std::vector<std::string>>& argumentsDesContraintes();

// "objet(62, 1, 1)" → "objet(Rokh tempéther #62, Bob, main)"
// une carte encore dans une bibliothèque garde son seul numéro
std::string faitsLisibles(const Etat& etat, const std::string& faits);
