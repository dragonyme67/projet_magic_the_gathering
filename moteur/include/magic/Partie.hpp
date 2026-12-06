#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "magic/Action.hpp"
#include "magic/ArbitreBasique.hpp"
#include "magic/Carte.hpp"
#include "magic/Effets.hpp"
#include "magic/Etat.hpp"
#include "magic/Journal.hpp"

namespace magic {

struct Resultat {
    bool accepte = false;
    std::string refus;  // vide si accepté
    std::string regle;  // règle du refus
    std::map<std::string, int> parametres;
    std::vector<Evenement> evenements;
    bool partieTerminee = false;
    int vainqueur = -1;  // -1 : pas de vainqueur (partie en cours ou nulle)
};

class Partie {
public:
    // un joueur par deck ; même graine = même mélange
    Partie(const std::vector<Deck>& decks, unsigned graine,
           std::unique_ptr<Arbitre> arbitre = std::make_unique<ArbitreBasique>(),
           int mainInitiale = 7);

    Resultat appliquer(JoueurId joueur, const Action& action);

    // pour chaque « target » du sort (mode choisi), les cibles légales ; vide si l'objet est inconnu
    std::vector<std::vector<Cible>> ciblesPossibles(JoueurId joueur, ObjetId objet, int mode) const;

    void modeBac(bool actif) { etat_.modeBac = actif; }

    const Etat& etat() const { return etat_; }
    const std::vector<Evenement>& journal() const { return journal_.evenements; }

private:
    int tirer(int max);  // 0 .. max-1
    void melanger(std::vector<ObjetId>& cartes);
    // réactions de l'arbitre jusqu'à ce que plus rien ne change ; `curseur` = premier événement à traiter
    void stabiliser(Effets& fx, int curseur);

    Etat etat_;
    Journal journal_;
    std::unique_ptr<Arbitre> arbitre_;
};

}
