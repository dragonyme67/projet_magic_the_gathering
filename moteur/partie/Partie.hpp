#pragma once

#include <memory>
#include <vector>

#include "actions/Action.hpp"
#include "cartes/Deck.hpp"
#include "etat/Caracteristiques.hpp"
#include "etat/Etat.hpp"
#include "journal/Journal.hpp"
#include "journal/LigneDeTrace.hpp"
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
    // faits du joueur, règles et faits qui mènent à l'événement ou en découlent ; taille du journal : actions sans événement
    std::vector<LigneDeTrace> tracesDe(int numero) const;

private:
    Resultat jouer(int joueur, const Action& action, Etat& etat, Journal& journal, Hasard& hasard, std::vector<LigneDeTrace>* traces) const;

    Etat etat_;
    Journal journal_;
    Hasard hasard_;
    // un bloc par appliquer, partagé entre copies de la partie
    std::vector<std::shared_ptr<const std::vector<LigneDeTrace>>> traces_;
};
