#pragma once

#include <json/json.h>

#include "partie/Partie.hpp"

// format d'openapi.yaml ; manaManquant et xMaximum calculés par Partie::essayer
Json::Value partieJson(const Partie& partie, unsigned graine);

Json::Value evenementJson(const Partie& partie, int numero);
// du numéro depuis à la fin du journal
Json::Value evenementsJson(const Partie& partie, int depuis);
