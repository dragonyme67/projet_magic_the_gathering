#pragma once

#include <vector>

#include "actions/Action.hpp"
#include "cartes/Deck.hpp"
#include "etat/Caracteristiques.hpp"
#include "etat/Etat.hpp"
#include "journal/Journal.hpp"
#include "partie/Hasard.hpp"
#include "partie/Resultat.hpp"

class Partie {
public:
    Partie(const std::vector<Deck>& decks, unsigned graine, const std::vector<std::shared_ptr<const Carte>>& jetons = {});
    explicit Partie(const Etat& depart);

    Resultat appliquer(int joueur, const Action& action);
    Resultat essayer(int joueur, const Action& action) const;
    std::vector<std::vector<Cible>> ciblesPossibles(int joueur, int objet, int mode = 0, int capacite = -1) const;

    const Etat& etat() const;
    std::vector<Caracteristiques> caracteristiques() const;
    const Journal& journal() const;

private:
    Resultat jouer(int joueur, const Action& action, Etat& etat, Journal& journal, Hasard& hasard) const;

    Etat etat_;
    Journal journal_;
    Hasard hasard_;
};
