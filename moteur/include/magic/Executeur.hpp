#pragma once

#include "magic/Action.hpp"
#include "magic/Effets.hpp"

namespace magic {

// Partie mécanique d'une action déjà validée par l'arbitre
void executer(Effets& fx, JoueurId joueur, const Action& action);

// Premier tour de la partie : dégagement, puis entretien du premier joueur
void commencerPartie(Effets& fx);

// Met sur la pile les capacités déclenchées en attente, joueur actif d'abord (APNAP) ;
// un joueur qui en a plusieurs choisit l'ordre. Vrai si quelque chose a changé.
bool empilerLesDeclencheurs(Effets& fx);

}
