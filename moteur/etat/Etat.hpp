#pragma once

#include <vector>

#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "etat/Combat.hpp"
#include "etat/ChoixEnAttente.hpp"
#include "etat/DeclencheurEnAttente.hpp"
#include "etat/EffetContinu.hpp"
#include "etat/ElementPile.hpp"
#include "etat/Joueur.hpp"
#include "etat/Objet.hpp"

struct Etat {
    std::vector<Joueur> joueurs;
    std::vector<Objet> objets;              
    int tour = 1;
    int joueurActif = 0;
    int etape = etape_principale_1;
    int joueurAttendu = 0;
    int decisionAttendue = decision_priorite;
    int passesDePriorite = 0;
    std::vector<ElementPile> pile;          // sommet = dernier
    std::vector<Attaque> combat;
    std::vector<EffetContinu> effets;
    std::vector<DeclencheurEnAttente> declencheurs;
    ChoixEnAttente choix;
    std::vector<std::shared_ptr<const Carte>> jetons;   // cartes de jetons créables, chargées au démarrage
    bool partieTerminee = false;
    int vainqueur = -1;                     // -1 : pas de vainqueur (partie en cours ou nulle)

    std::vector<int> dans(int joueur, int zone) const;
};
