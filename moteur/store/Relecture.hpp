#pragma once

#include <vector>

#include "codes/Refus.hpp"
#include "etat/Caracteristiques.hpp"
#include "etat/Etat.hpp"

// reconstruit Etat depuis faits de base
class Relecture {
public:
    explicit Relecture(const Etat& avant);  // garde cartes et noms

    void tour(int numero);
    void vie(int joueur, int points);
    void objet(int id, int controleur, int zone);
    void proprietaire(int id, int joueur);
    void position(int id, int rang);
    void engage(int id);
    void arriveAuTour(int id, int tour);
    void compteur(int id, int force, int endurance, int nombre);
    void refus(int code, int valeur);

    // faits déduits
    void stats(int id, int force, int endurance);
    void aMotCle(int id, int motCle);
    void malDInvocation(int id);

    const Etat& etat() const;
    const std::vector<Caracteristiques>& caracteristiques() const;   // indice = id d'objet
    bool aRefuse() const;
    int codeDuRefus() const;
    int valeurDuRefus() const;

private:
    Etat etat_;
    std::vector<Caracteristiques> caracteristiques_;
    bool aRefuse_ = false;
    int codeDuRefus_ = refus_aucun;
    int valeurDuRefus_ = 0;
};
