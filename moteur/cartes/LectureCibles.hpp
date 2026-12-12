#pragma once

#include <string>

#include "cartes/ExigenceDeCible.hpp"

// groupe en minuscules : « target creature you control », « any target », « another target attacking creature »…
// false si non lu
bool lireCible(const std::string& groupe, ExigenceDeCible& exigence);
