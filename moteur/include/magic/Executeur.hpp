#pragma once

#include "magic/Action.hpp"
#include "magic/Effets.hpp"

namespace magic {

// Partie mécanique d'une action déjà validée par l'arbitre
void executer(Effets& fx, JoueurId joueur, const Action& action);

}
