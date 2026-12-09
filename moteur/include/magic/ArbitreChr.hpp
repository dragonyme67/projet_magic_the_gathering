#pragma once

#include "magic/Arbitre.hpp"
#include "magic/ArbitreBasique.hpp"

namespace magic {

class ArbitreChr : public Arbitre {
public:
    Verdict valider(const Etat& etat, JoueurId joueur, const Action& action) const override;
    Zone remplacerZone(const Etat& etat, ObjetId objet, Zone origine, Zone destination) const override;
    bool verifierEtat(const Etat& etat, Operation& operation) override;
    void reagir(const Etat& etat, const Evenement& evenement, Operation& operation) override;
    void resoudre(const Etat& etat, const ElementPile& element, Operation& operation) override;

private:
    ArbitreBasique base_;
};

}