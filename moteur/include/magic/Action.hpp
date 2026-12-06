#pragma once

#include "magic/Etat.hpp"

namespace magic {


// Piocher, Deplacer, Engager, Degager, ChangerVie, FinDuTour et Empiler sont des actions de bac à sable (Etat::modeBac)
enum class TypeAction { Piocher, Deplacer, Engager, Degager, ChangerVie, FinDuTour, JouerTerrain, PasserPriorite, ActiverCapaciteMana, Empiler };

// Champs utilisés : Deplacer (objet, zone) · Engager, Degager (objet) · ChangerVie (cible, delta) · JouerTerrain (objet)
// ActiverCapaciteMana (objet, mana) · Empiler (objet)
struct Action {
    TypeAction type = TypeAction::Piocher;
    ObjetId objet = kAucunObjet;
    Zone zone = Zone::Main;
    JoueurId cible = 0;
    int delta = 0;
    Mana mana = Mana::Nombre;  // couleur choisie (Nombre = pas de choix)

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
    static Action activerCapaciteMana(ObjetId objet, Mana mana = Mana::Nombre) {
        Action a;
        a.type = TypeAction::ActiverCapaciteMana;
        a.objet = objet;
        a.mana = mana;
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
    static Action empiler(ObjetId objet) {
        Action a;
        a.type = TypeAction::Empiler;
        a.objet = objet;
        return a;
    }

};

}
