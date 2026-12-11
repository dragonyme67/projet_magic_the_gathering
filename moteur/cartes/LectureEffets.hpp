#pragma once

#include <string>
#include <vector>

#include "cartes/Effet.hpp"
#include "cartes/ExigenceDeCible.hpp"

// texte en minuscules, sans rappel, nom de la carte remplacé par « this »
std::string normaliser(const std::string& texte, const std::string& nom);

// phrases d'effet (« draw two cards », « this deals 3 damage to any target »…) ;
// false si une proposition n'est pas lue : rien n'est alors ajouté
bool lireEffets(const std::string& texte, std::vector<Effet>& effets, std::vector<ExigenceDeCible>& cibles);
