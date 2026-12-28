#pragma once

#include <memory>
#include <vector>

#include "cartes/Carte.hpp"
#include "codes/Durees.hpp"
#include "codes/Retenus.hpp"
#include "codes/Zones.hpp"

const int jeton_copie = 1000;               // Objet::jeton d'une copie ou d'un emblème : carte de l'original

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
    int jeton = -1;
    int attacheA = -1;
    int loyaute = 0;                        // planeswalker en jeu
    int loyauteActiveeAuTour = 0;
    int exileePar = -1;                     // source de l'exil
    int lienDExil = lien_jusqu_au_depart;
    int jouablePar = -1;                    // joueur qui peut jouer cette carte hors de sa main
    int dureeJouable = duree_fin_du_tour;
    bool payeeAvecToutMana = false;
    bool exileeApresResolution = false;     // au lieu d'aller au cimetière
};
