#pragma once

#include <memory>
#include <vector>

#include "magic/Action.hpp"
#include "magic/Carte.hpp"
#include "magic/Etat.hpp"
#include "magic/Evenement.hpp"
#include "magic/Options.hpp"
#include "magic/Partie.hpp"

namespace magic {

// Ce qu'il faut pour rejouer une partie : graine, réglages, actions demandées
struct Sauvegarde {
    unsigned graine = 0;
    Options options;
    std::vector<ActionJouee> actions;
};

// Point d'entrée du moteur (console, Drogon). Une partie à la fois, pas thread-safe.
class Game {
public:
    explicit Game(const std::vector<Deck>& decks);

    // Les decks sont validés : std::invalid_argument avec l'explication s'ils sont refusés.
    // Sans graine : l'heure. Sans réglages : tirage au sort du premier joueur et mulligan.
    void lancer();
    void lancer(unsigned graine);
    void lancer(unsigned graine, const Options& options);
    void terminer();
    // sans partie : std::runtime_error
    void modeBac(bool actif);
    std::vector<std::vector<Cible>> ciblesPossibles(JoueurId joueur, ObjetId objet, int mode) const;

    bool enCours() const { return partie_ != nullptr; }
    unsigned graine() const { return graine_; }

    // sans partie : refus « Aucune partie en cours »
    Resultat appliquer(JoueurId joueur, const Action& action);

    // sans partie : std::runtime_error
    const Etat& etat() const;
    const std::vector<Evenement>& journal() const;
    Sauvegarde sauvegarde() const;
    // relance la partie sauvegardée et rejoue ses actions
    void reprendre(const Sauvegarde& sauvegarde);

private:
    void exigerPartie() const;

    std::vector<Deck> decks_;
    std::unique_ptr<Partie> partie_;
    unsigned graine_ = 0;
    Options options_;
};

}
