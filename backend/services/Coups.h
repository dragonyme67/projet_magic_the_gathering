#pragma once

#include <json/json.h>

#include <string>

#include "partie/Partie.hpp"

// route et corps JSON d'openapi.yaml → actions du moteur, appliquées à la partie.
// erreur non vide : corps invalide, rien n'est joué. Route sans action : refus_pas_encore_gere, rien n'est joué.
// Déterministe : rejouer les mêmes requêtes sur la même graine redonne la même partie (sauvegarde).
Resultat jouerRequete(Partie& partie, const std::string& route, const Json::Value& corps, std::string& erreur);
