#pragma once

#include <string>
#include <vector>

#include "magic/Partie.hpp"

void verifier(bool condition, const std::string& message);
// affiche le bilan ; code de sortie du programme
int resumer();

// deux joueurs, Alice et Bob, mêmes cartes
std::vector<magic::Deck> creerDecks(int cartesParDeck = 10, const std::string& ligneType = "");
std::vector<magic::Deck> creerDecksDeTerrains(const std::string& ligneType, const std::string& texteOracle);

// passe d'étape en étape (au maximum 60 fois) jusqu'à l'étape voulue
void allerEn(magic::Partie& partie, magic::Etape etape);
