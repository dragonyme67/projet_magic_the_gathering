#include "magic/ValidateurDeck.hpp"

namespace magic {

std::string validerDeck(const Deck& deck) {
    const int taille = deck.cartes.size();
    if (taille < kTailleMinimaleDeDeck) {
        return "Le deck de " + deck.joueur + " compte " + std::to_string(taille) + " cartes : il en faut au moins " + std::to_string(kTailleMinimaleDeDeck) + ".";
    }
    for (const Carte& carte : deck.cartes) {
        if (!carte.codeSet.empty() && carte.codeSet != kSetAutorise) {
            return "Le deck de " + deck.joueur + " contient « " + carte.nom + " », qui n'est pas une carte de Kaladesh.";
        }
    }
    return "";
}

}
