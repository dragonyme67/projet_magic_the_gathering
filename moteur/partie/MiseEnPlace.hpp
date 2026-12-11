#pragma once

#include <vector>

#include "cartes/Deck.hpp"
#include "etat/Etat.hpp"
#include "partie/Hasard.hpp"

Etat miseEnPlace(const std::vector<Deck>& decks, Hasard& hasard);
void ajouterBibliotheque(Etat& etat, int joueur, const Deck& deck, Hasard& hasard);
