#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cartes/Carte.hpp"

// jetons de Kaladesh (set tkld) à force fixe : une carte par nom (Servo, Thopter, Beast)
std::vector<std::shared_ptr<const Carte>> lireJetons(const std::string& fichierBase);
