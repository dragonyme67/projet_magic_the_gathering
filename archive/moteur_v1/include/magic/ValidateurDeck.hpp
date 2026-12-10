#pragma once

#include <string>

#include "magic/Carte.hpp"

namespace magic {

const int kTailleMinimaleDeDeck = 40;
const char* const kSetAutorise = "kld";

// Chaîne vide si le deck est jouable, sinon l'explication du refus
std::string validerDeck(const Deck& deck);

}
