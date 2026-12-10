#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "magic/Action.hpp"
#include "magic/ArbitreBasique.hpp"
#include "magic/Carte.hpp"
#include "magic/Operation.hpp"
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
    int vainqueur = -1;  // -1 = pas de vainqueur (partie en cours ou nulle)
};

// Une action demandée, acceptée ou non : la liste suffit à rejouer la partie
struct ActionJouee {
    JoueurId joueur = 0;
    Action action;
};

class Partie {
public:
  

    Partie(const std::vector<Deck>& decks, unsigned graine,
           std::unique_ptr<Arbitre> arbitre = std::make_unique<ArbitreBasique>(),
           const Options& options = Options());

    Resultat appliquer(JoueurId joueur, const Action& action);

    

    std::vector<std::vector<Cible>> ciblesPossibles(JoueurId joueur, ObjetId objet, int mode, int capacite = -1) const;

    void modeBac(bool actif) { etat_.modeBac = actif; }

    const Etat& etat() const { return etat_; }
    const std::vector<Evenement>& journal() const { return journal_.evenements; }
    const std::vector<ActionJouee>& historique() const { return historique_; }

private:
    // réactions de l'arbitre jusqu'à ce que plus rien ne change
    void stabiliser(Operation& operation, int curseur);

    Etat etat_;
    Journal journal_;
    std::unique_ptr<Arbitre> arbitre_;
    std::vector<ActionJouee> historique_;
};

// Mana qu'il manque dans la réserve du joueur pour lancer l'objet (capacite = -1) ou activer sa capacité
// numéro capacite (rang dans lireCapacites), avec X = valeurX ; 0 si la réserve suffit
int manaManquant(const Etat& etat, JoueurId joueur, ObjetId objet, int capacite = -1, int valeurX = 0);

// Énergie qu'il manque au joueur pour lancer l'objet (capacite = -1) ou activer sa capacité ; 0 s'il en a assez
int energieManquante(const Etat& etat, JoueurId joueur, ObjetId objet, int capacite = -1);

// Plus grand X que la réserve permet de payer pour lancer l'objet ; -1 si même X = 0 n'est pas payable
int xMaximum(const Etat& etat, JoueurId joueur, ObjetId objet);

}
