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
    // jetons : cartes que les effets peuvent créer (lireJetons)
    Partie(const std::vector<Deck>& decks, unsigned graine, const std::vector<std::shared_ptr<const Carte>>& jetons = {});
    explicit Partie(const Etat& depart);

    Resultat appliquer(int joueur, const Action& action);
    Resultat essayer(int joueur, const Action& action) const;
    // par rang d'exigence du sort, les cibles que les règles acceptent
    // sort modal : cibles du mode ; mode hors des modes : aucun rang ; capacite >= 0 : capacité activée ou de loyauté de l'objet
    std::vector<std::vector<Cible>> ciblesPossibles(int joueur, int objet, int mode = 0, int capacite = -1) const;

    const Etat& etat() const;
    // caractéristiques déduites (bonus, statiques, types donnés), par objet
    std::vector<Caracteristiques> caracteristiques() const;
    const Journal& journal() const;

private:
    Resultat jouer(int joueur, const Action& action, Etat& etat, Journal& journal, Hasard& hasard) const;

    Etat etat_;
    Journal journal_;
    Hasard hasard_;
};
