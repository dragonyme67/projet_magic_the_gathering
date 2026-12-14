#pragma once

#include <string>
#include <vector>

#include "cartes/Effet.hpp"
#include "cartes/ExigenceDeCible.hpp"

std::string normaliser(const std::string& texte, const std::string& nom);

bool lireEffets(const std::string& texte, std::vector<Effet>& effets, std::vector<ExigenceDeCible>& cibles);

bool lireBonus(const std::string& texte, Effet& effet);
