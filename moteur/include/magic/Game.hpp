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


struct Sauvegarde {
    unsigned graine = 0;
    Options options;
    std::vector<ActionJouee> actions;
};


class Game {
public:
    explicit Game(const std::vector<Deck>& decks);

    
    void lancer();
    void lancer(unsigned graine);
    void lancer(unsigned graine, const Options& options);
    void terminer();
    
    void modeBac(bool actif);
    std::vector<std::vector<Cible>> ciblesPossibles(JoueurId joueur, ObjetId objet, int mode, int capacite = -1) const;

    bool enCours() const { return partie_ != nullptr; }
    unsigned graine() const { return graine_; }

    // sans partie, refus « Aucune partie en cours »
    Resultat appliquer(JoueurId joueur, const Action& action);
    Resultat avancerJusqua(Etape etape);
    Resultat resoudrePile();

    // sans partie, std::runtime_error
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
