#pragma once

#include <map>
#include <string>

#include "magic/Action.hpp"
#include "magic/Etat.hpp"
#include "magic/Evenement.hpp"

namespace magic {

class Operation;

struct Verdict {
    std::string regle;
    std::map<std::string, int> parametres;

    bool refuse() const { return !regle.empty(); }
};

// Les règles du jeu : l'Executeur sait faire, l'arbitre sait si on peut et ce qui s'ensuit
class Arbitre {
public:
    virtual ~Arbitre() = default;

    // lecture seule ; regle vide = autorisé
    virtual Verdict valider(const Etat& etat, JoueurId joueur, const Action& action) const = 0;
    // déclencheurs et remplacements, écrits par operation
    virtual void reagir(const Etat&, const Evenement&, Operation&) {}
    // une passe d'actions basées sur l'état ; vrai si quelque chose a changé
    virtual bool verifierEtat(const Etat&, Operation&) { return false; }
    // remplacement : où va réellement la carte qui devait aller en `destination`
    virtual Zone remplacerZone(const Etat&, ObjetId, Zone, Zone destination) const { return destination; }
    // effet d'un sort ou d'une capacité
    virtual void resoudre(const Etat&, const ElementPile&, Operation&) {}
};

class ArbitrePermissif : public Arbitre {
public:
    Verdict valider(const Etat&, JoueurId, const Action&) const override { return Verdict(); }
};

}
