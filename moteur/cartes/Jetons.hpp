#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cartes/Carte.hpp"

std::vector<std::shared_ptr<const Carte>> lireJetons(const std::string& fichierBase);
