#pragma once

#include <vector>

#include "magic/Etat.hpp"

namespace magic {


// Piocher, Deplacer, Engager, Degager, ChangerVie, FinDuTour, Empiler et Surveiller sont des actions de bac à sable (Etat::modeBac)
enum class TypeAction { Piocher, Deplacer, Engager, Degager, ChangerVie, FinDuTour, JouerTerrain, PasserPriorite, ActiverCapaciteMana, Empiler, LancerSort, Choisir, Surveiller, DeclarerAttaquants, DeclarerBloqueurs, RepartirDegats, Abandonner, ActiverCapacite, Piloter, Mulligan, GarderMain };

// Champs utilisés : Deplacer (objet, zone) · Engager, Degager (objet) · ChangerVie (cible, delta) · JouerTerrain (objet)
// ActiverCapaciteMana (objet, mana, capacite) · Empiler (objet) · LancerSort (objet, x, paiement, cibles, mode)
// Choisir (choix) · Surveiller (delta = nombre de cartes)
// ActiverCapacite (objet, capacite, x, paiement, cibles) · Piloter (objet = le véhicule, choix = l'équipage)
// DeclarerAttaquants, DeclarerBloqueurs (liens) · RepartirDegats (objet = l'attaquant, choix = dégâts par bloqueur puis surplus)
// attaquant → joueur ou planeswalker attaqué, ou bloqueur → attaquant (`vers.id`)
struct Lien {
    ObjetId de = kAucunObjet;
    Cible vers;
};

struct Action {
    TypeAction type = TypeAction::Piocher;
    ObjetId objet = kAucunObjet;
    Zone zone = Zone::Main;
    JoueurId cible = 0;
    int delta = 0;
    Mana mana = Mana::Nombre;  // couleur choisie (Nombre = pas de choix)
    int x = 0;                 // valeur de {X}
    std::vector<int> paiement;  // mana dépensé par couleur ; vide = appariement automatique
    std::vector<Cible> cibles;  // dans l'ordre des « target » du texte
    int mode = 0;               // « Choose one » : numéro du mode
    int capacite = 0;           // ActiverCapacite : rang dans lireCapacites
    std::vector<int> choix;     // réponse à un choix en attente
    std::vector<Lien> liens;

    static Action piocher() {
        Action a;
        a.type = TypeAction::Piocher;
        return a;
    }
    static Action deplacer(ObjetId objet, Zone zone) {
        Action a;
        a.type = TypeAction::Deplacer;
        a.objet = objet;
        a.zone = zone;
        return a;
    }
    static Action engager(ObjetId objet) {
        Action a;
        a.type = TypeAction::Engager;
        a.objet = objet;
        return a;
    }
    // `capacite` : rang parmi les capacités de mana de la carte
    static Action activerCapaciteMana(ObjetId objet, Mana mana = Mana::Nombre, int capacite = 0) {
        Action a;
        a.type = TypeAction::ActiverCapaciteMana;
        a.objet = objet;
        a.mana = mana;
        a.capacite = capacite;
        return a;
    }
    static Action degager(ObjetId objet) {
        Action a;
        a.type = TypeAction::Degager;
        a.objet = objet;
        return a;
    }
    static Action changerVie(JoueurId cible, int delta) {
        Action a;
        a.type = TypeAction::ChangerVie;
        a.cible = cible;
        a.delta = delta;
        return a;
    }
    static Action finDuTour() {
        Action a;
        a.type = TypeAction::FinDuTour;
        return a;
    }
    static Action jouerTerrain(ObjetId objet) {
        Action a;
        a.type = TypeAction::JouerTerrain;
        a.objet = objet;
        return a;
    }
    static Action passerPriorite() {
        Action a;
        a.type = TypeAction::PasserPriorite;
        return a;
    }
    static Action lancerSort(ObjetId objet, int x = 0) {
        Action a;
        a.type = TypeAction::LancerSort;
        a.objet = objet;
        a.x = x;
        return a;
    }
    static Action choisir(const std::vector<int>& choix) {
        Action a;
        a.type = TypeAction::Choisir;
        a.choix = choix;
        return a;
    }
    static Action declarerAttaquants(const std::vector<Lien>& liens) {
        Action a;
        a.type = TypeAction::DeclarerAttaquants;
        a.liens = liens;
        return a;
    }
    static Action declarerBloqueurs(const std::vector<Lien>& liens) {
        Action a;
        a.type = TypeAction::DeclarerBloqueurs;
        a.liens = liens;
        return a;
    }
    static Action repartirDegats(ObjetId attaquant, const std::vector<int>& quantites) {
        Action a;
        a.type = TypeAction::RepartirDegats;
        a.objet = attaquant;
        a.choix = quantites;
        return a;
    }
    static Action activerCapacite(ObjetId objet, int capacite) {
        Action a;
        a.type = TypeAction::ActiverCapacite;
        a.objet = objet;
        a.capacite = capacite;
        return a;
    }
    static Action piloter(ObjetId vehicule, const std::vector<int>& equipage) {
        Action a;
        a.type = TypeAction::Piloter;
        a.objet = vehicule;
        a.choix = equipage;
        return a;
    }
    // mise en place : une nouvelle main de 7 cartes, ou garder la main (et remettre une carte par mulligan sous la bibliothèque)
    static Action mulligan() {
        Action a;
        a.type = TypeAction::Mulligan;
        return a;
    }
    static Action garderMain() {
        Action a;
        a.type = TypeAction::GarderMain;
        return a;
    }
    static Action abandonner() {
        Action a;
        a.type = TypeAction::Abandonner;
        return a;
    }
    static Action surveiller(int nombre) {
        Action a;
        a.type = TypeAction::Surveiller;
        a.delta = nombre;
        return a;
    }
    static Action empiler(ObjetId objet) {
        Action a;
        a.type = TypeAction::Empiler;
        a.objet = objet;
        return a;
    }

};

}
