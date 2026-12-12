#pragma once

#include <memory>
#include <vector>

#include "cartes/Carte.hpp"
#include "codes/Zones.hpp"

struct Compteur {
    int force = 0;
    int endurance = 0;
    int nombre = 0;
};

struct Objet {
    int id = 0;
    std::shared_ptr<const Carte> carte;
    int proprietaire = 0;
    int controleur = 0;
    int zone = zone_bibliotheque;
    int position = 0;                       // 0 = dessus de bibliothèque
    bool engage = false;
    int arriveAuTour = 0;
    int degatsMarques = 0;
    bool blesseParContactMortel = false;
    std::vector<Compteur> compteurs;
    int jeton = -1;                         // indice dans Etat::jetons ; -1 : carte
    int attacheA = -1;                      // équipement ou aura : objet auquel il est attaché
    int loyaute = 0;                        // planeswalker en jeu
    int loyauteActiveeAuTour = 0;           // 606.3 : tour de la dernière capacité de loyauté
};
