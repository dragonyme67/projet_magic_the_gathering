#pragma once

#include <json/json.h>

#include <string>

#include "magic/Game.hpp"

namespace magic {

Json::Value sauvegardeVersJson(const Sauvegarde& sauvegarde);

// Faux avec l'explication dans `erreur` si le JSON n'a pas le bon format
bool sauvegardeDepuisJson(const Json::Value& json, Sauvegarde& sauvegarde, std::string& erreur);

}
