#pragma once

#include <memory>
#include <string>
#include <vector>

#include "magic/Action.hpp"
#include "magic/ArbitreChr.hpp"
#include "magic/Carte.hpp"
#include "magic/Etat.hpp"
#include "magic/Journal.hpp"

namespace magic {

struct Resultat {
    bool accepte = false;
    std::string refus;  // vide si accepté
    std::vector<Evenement> evenements;
};

class Partie {
    
    private:
        
    
        int tirer(int max);  // 0 .. max-1
        void melanger(std::vector<ObjetId>& cartes);
    
        Etat etat_;
        Journal journal_;
        std::unique_ptr<Arbitre> arbitre_;
    
    public:
    // un joueur par deck ; même graine = même mélange
    Partie(const std::vector<Deck>& decks, unsigned graine,
           std::unique_ptr<Arbitre> arbitre = std::make_unique<ArbitreChr>(),
           int mainInitiale = 7);

    Resultat appliquer(JoueurId joueur, const Action& action);

    const Etat& etat() const { return etat_; }
    const std::vector<Evenement>& journal() const { return journal_.evenements; }

};

}
