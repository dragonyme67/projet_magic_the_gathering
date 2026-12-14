#pragma once

#include <json/json.h>

#include <string>

#include "partie/Partie.hpp"

Resultat jouerRequete(Partie& partie, const std::string& route, const Json::Value& corps, std::string& erreur);
