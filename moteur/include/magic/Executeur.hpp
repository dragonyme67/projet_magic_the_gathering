#pragma once

#include "magic/Action.hpp"
#include "magic/Effets.hpp"

namespace magic {

// Partie mécanique d'une action déjà validée par l'arbitre
void executer(Effets& fx, JoueurId joueur, const Action& action);

// Premier tour de la partie : dégagement, puis entretien du premier joueur
void commencerPartie(Effets& fx);

}
