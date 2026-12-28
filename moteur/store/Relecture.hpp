#pragma once

#include <map>
#include <vector>

#include "codes/Refus.hpp"
#include "etat/Caracteristiques.hpp"
#include "etat/Etat.hpp"


class REGLES;

class Relecture {
public:
    explicit Relecture(const Etat& avant); 
    void relier(REGLES& store);             // pour copier : les règles écrivent alors dans ce store

    // appelée par les règles : objet créé avec la carte de l'original, faits de carte ajoutés au store
    void copier(int copie, int original);

    void tour(int numero);
    void joueurActif(int joueur);
    void etape(int code);
    void attente(int joueur, int decision);
    void passes(int nombre);
    void partieTerminee();
    void vainqueur(int joueur);
    void aPerdu(int joueur);
    void vie(int joueur, int points);
    void energie(int joueur, int nombre);
    void terrainsJoues(int joueur, int nombre);
    void sortsLances(int joueur, int nombre);
    void marqueurPose(int joueur);
    void mana(int joueur, int couleur, int nombre);
    void aPiocheDansLeVide(int joueur);
    void objet(int id, int controleur, int zone);
    void proprietaire(int id, int joueur);
    void position(int id, int rang);
    void engage(int id);
    void arriveAuTour(int id, int tour);
    void degatsMarques(int id, int nombre);
    void blesseParContactMortel(int id);
    void compteur(int id, int force, int endurance, int nombre);
    void elementPile(int id, int position, int genre, int source, int controleur, int capacite, int x, int mode);
    void cibleElement(int element, int rang, int estUnJoueur, int id);
    void retenu(int element, int objet, int role);
    void nombreRetenu(int element, int nombre);
    void attaque(int attaquant, int joueur);
    void bloque(int bloqueur, int attaquant);
    void repartition(int attaquant, int bloqueur, int degats);
    void bonus(int objet, int force, int endurance, int duree, int source);
    void preventionCombat(int duree, int source);
    void preventionSource(int joueur, int source, int duree);
    void controleARendre(int objet, int joueur, int duree);
    void exilALaFin(int objet);
    void exileePar(int id, int source, int lien);
    void jouable(int id, int joueur, int duree, int avecToutMana);
    void exileeApresResolution(int id);
    void attacheA(int objet, int cible);
    void loyaute(int objet, int loyaute);
    void loyauteActiveeAuTour(int objet, int tour);
    void attaquePlaneswalker(int attaquant, int planeswalker);
    void effetType(int objet, int type, int duree, int source);
    void typeDeduit(int objet, int type);
    void effetMotCle(int objet, int motCle, int duree, int source);
    void choixEnAttente(int joueur, int genre, int source, int capacite, int min, int max);
    void option(int rang, int valeur);
    void choixReprise(int element, int rangDEffet);
    void jeton(int id, int carte);
    void declencheurEnAttente(int source, int capacite, int controleur, int cause);
    void refus(int code, int valeur);

    // faits déduits
    void stats(int id, int force, int endurance);
    void aMotCle(int id, int motCle);
    void malDInvocation(int id);

    void finir();                           // pile sans trou, éléments complets

    const Etat& etat() const;
    const std::vector<Caracteristiques>& caracteristiques() const;   // indice = id d'objet
    bool aRefuse() const;
    int codeDuRefus() const;
    int valeurDuRefus() const;

private:
    Attaque& attaqueDe(int attaquant);   // créée si pas encore relue
    Objet& objetRelu(int id);
    Caracteristiques& caracteristiquesRelues(int id);

    REGLES* store_ = nullptr;
    // élément → ce qui le complète, relu avant ou après lui
    std::map<int, std::map<int, Cible>> cibles_;
    std::map<int, std::vector<Retenu>> retenus_;
    std::map<int, int> nombresRetenus_;
    std::map<int, ElementPile> elementsParPosition_;

    Etat etat_;
    std::vector<Caracteristiques> caracteristiques_;
    bool aRefuse_ = false;
    int codeDuRefus_ = refus_aucun;
    int valeurDuRefus_ = 0;
};
