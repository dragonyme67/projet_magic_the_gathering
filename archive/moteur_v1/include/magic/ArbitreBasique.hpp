#pragma once

#include <string>
#include <vector>

#include "magic/Arbitre.hpp"

namespace magic {

// Règles écrites en C++, provisoires : chacune porte un nom, comme une règle CHR
class ArbitreBasique : public Arbitre {
public:
    Verdict valider(const Etat& etat, JoueurId joueur, const Action& action) const override;

    Zone remplacerZone(const Etat& etat, ObjetId objet, Zone origine, Zone destination) const override;
    bool verifierEtat(const Etat& etat, Operation& operation) override;
    void reagir(const Etat& etat, const Evenement& evenement, Operation& operation) override;
    void resoudre(const Etat& etat, const ElementPile& element, Operation& operation) override;

    static std::vector<std::string> regles();
};

}
