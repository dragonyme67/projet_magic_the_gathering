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

// les joueurs passent la priorité l'un après l'autre jusqu'au changement d'étape (pile vide)
// une défausse demandée au nettoyage est faite d'office, les déclarations d'attaquants et de bloqueurs sont vides ; événements = ceux de toutes les passes
magic::Resultat avancerEtape(magic::Partie& partie);
// avancerEtape en boucle (60 étapes au maximum) jusqu'à l'étape voulue
void allerEn(magic::Partie& partie, magic::Etape etape);
