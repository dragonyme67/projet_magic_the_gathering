#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cartes/CapaciteMana.hpp"

// pour l'instant capacités de mana seules ; autres lignes ignorées
std::vector<std::shared_ptr<const Capacite>> lireCapacites(const std::string& texteOracle, const std::vector<int>& types);

std::vector<std::string> lignes(const std::string& texte);
std::shared_ptr<const CapaciteMana> capaciteImplicite(int type);
std::shared_ptr<const CapaciteMana> lireCapaciteMana(const std::string& ligne);
bool lireCouleurs(const std::string& produit, std::vector<int>& couleurs);
