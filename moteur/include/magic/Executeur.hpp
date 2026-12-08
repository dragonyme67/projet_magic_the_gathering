#pragma once

#include "magic/Action.hpp"
#include "magic/Operation.hpp"

namespace magic {


void executer(Operation& operation, JoueurId joueur, const Action& action);
void commencerPartie(Operation& operation);
bool empilerLesDeclencheurs(Operation& operation);

}
