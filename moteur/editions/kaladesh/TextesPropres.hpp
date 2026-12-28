#pragma once

#include <string>

#include "cartes/Lecture.hpp"

// texte entier, trop particulier pour la lecture générale ; normalisé, sans point final
bool lireTextePropre(const std::string& texte, Lecture& lecture);
