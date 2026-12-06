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
#include "magic/Options.hpp"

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

// Une action demandée, acceptée ou non : la liste suffit à rejouer la partie
struct ActionJouee {
    JoueurId joueur = 0;
    Action action;
};

class Partie {
public:
    // un joueur par deck ; même graine et mêmes actions = même partie
    Partie(const std::vector<Deck>& decks, unsigned graine,
           std::unique_ptr<Arbitre> arbitre = std::make_unique<ArbitreBasique>(),
           const Options& options = Options());

    Resultat appliquer(JoueurId joueur, const Action& action);

    // pour chaque « target » du sort (mode choisi), les cibles légales ; vide si l'objet est inconnu
    // `capacite` >= 0 : cibles de cette capacité (rang dans lireCapacites) au lieu de celles du sort
    std::vector<std::vector<Cible>> ciblesPossibles(JoueurId joueur, ObjetId objet, int mode, int capacite = -1) const;

    void modeBac(bool actif) { etat_.modeBac = actif; }

    const Etat& etat() const { return etat_; }
    const std::vector<Evenement>& journal() const { return journal_.evenements; }
    const std::vector<ActionJouee>& historique() const { return historique_; }

private:
    // réactions de l'arbitre jusqu'à ce que plus rien ne change ; `curseur` = premier événement à traiter
    void stabiliser(Effets& fx, int curseur);

    Etat etat_;
    Journal journal_;
    std::unique_ptr<Arbitre> arbitre_;
    std::vector<ActionJouee> historique_;
};

}
