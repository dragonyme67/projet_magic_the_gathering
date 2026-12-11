#include "ReglesREGLES.hh"
#include "codes/Zones.hpp"
#include "store/Projection.hpp"
#include "test/Test.hpp"

static Relecture deplacerPuisRelire(const Etat& etat, int objet, int zone) {
    Journal journal;
    Hasard hasard(1);
    Relecture relecture(etat);
    chr::Shared_obj<REGLES> store = REGLES::create(journal, hasard, relecture);
    projeter(etat, *store);
    store->deplacer(objet, zone);
    store->relire();
    return relecture;
}

static void auBoutDeLaZone() {
    Etat etat = etatDeDepart();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_main);
    int premier = ajouterObjet(etat, fabriquerTerrain(), 0, zone_champ_de_bataille);
    int dernier = ajouterObjet(etat, fabriquerTerrain(), 0, zone_champ_de_bataille);
    int milieu = ajouterObjet(etat, fabriquerTerrain(), 0, zone_champ_de_bataille);
    int chezBob = ajouterObjet(etat, fabriquerTerrain(), 1, zone_champ_de_bataille);
    etat.objets[premier].position = 1;
    etat.objets[dernier].position = 6;
    etat.objets[milieu].position = 2;
    etat.objets[chezBob].position = 9;
    Etat relu = deplacerPuisRelire(etat, ours, zone_champ_de_bataille).etat();
    verifier(relu.objets[ours].zone == zone_champ_de_bataille, "objet dans zone d'arrivée");
    verifier(relu.objets[ours].position == 7, "après plus grande position de ses objets dans zone");
}

static void zoneVide() {
    Etat etat = etatDeDepart();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_main);
    etat.objets[ours].position = 4;
    Etat relu = deplacerPuisRelire(etat, ours, zone_cimetiere).etat();
    verifier(relu.objets[ours].zone == zone_cimetiere && relu.objets[ours].position == 0, "zone vide : position 0");
}

static void arriveeEnJeu() {
    Etat etat = etatDeDepart();
    etat.tour = 3;
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_main);
    Relecture relecture = deplacerPuisRelire(etat, ours, zone_champ_de_bataille);
    verifier(relecture.etat().objets[ours].arriveAuTour == 3, "arrivée en jeu : tour noté");
    verifier(relecture.caracteristiques()[ours].malDInvocation, "arrivée en jeu : mal d'invocation recalculé");
    ajouterObjet(etat, fabriquerTerrain(), 0, zone_champ_de_bataille);
    relecture = deplacerPuisRelire(etat, ours, zone_champ_de_bataille);
    verifier(relecture.caracteristiques()[ours].malDInvocation, "arrivée après autres permanents : mal d'invocation recalculé");
}

static void autreZoneSansArrivee() {
    Etat etat = etatDeDepart();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_bibliotheque);
    Etat relu = deplacerPuisRelire(etat, ours, zone_main).etat();
    verifier(relu.objets[ours].arriveAuTour == 0, "main : pas d'arrivée en jeu");
}

static void quitterLeJeuRemetANeuf() {
    Etat etat = etatDeDepart();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    etat.objets[ours].engage = true;
    etat.objets[ours].arriveAuTour = 1;
    etat.objets[ours].compteurs = {Compteur{1, 1, 2}};
    const Objet& relu = deplacerPuisRelire(etat, ours, zone_cimetiere).etat().objets[ours];
    verifier(!relu.engage && relu.compteurs.empty() && relu.arriveAuTour == 0, "cimetière : dégagé, sans compteur, sans arrivée");
}

static void cimetiereDuProprietaire() {
    Etat etat = etatDeDepart();
    int vole = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    etat.objets[vole].controleur = 1;
    int dejaLa = ajouterObjet(etat, fabriquerCreature(1, 1, {}), 0, zone_cimetiere);
    const Objet& relu = deplacerPuisRelire(etat, vole, zone_cimetiere).etat().objets[vole];
    verifier(relu.controleur == 0 && relu.zone == zone_cimetiere, "cimetière du propriétaire, pas du contrôleur");
    verifier(relu.position == etat.objets[dejaLa].position + 1, "après cartes du cimetière du propriétaire");
}

static void resterEnJeuGardeTout() {
    Etat etat = etatDeDepart();
    etat.tour = 4;
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_pile);
    const Objet& relu = deplacerPuisRelire(etat, ours, zone_champ_de_bataille).etat().objets[ours];
    verifier(relu.controleur == 1 && relu.arriveAuTour == 4, "pile vers jeu : contrôleur gardé, arrivée notée");
}

static void reentreeUneSeuleArrivee() {
    Etat etat = etatDeDepart();
    etat.tour = 5;
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_exil);
    etat.objets[ours].arriveAuTour = 2;
    verifier(deplacerPuisRelire(etat, ours, zone_champ_de_bataille).etat().objets[ours].arriveAuTour == 5, "ancienne arrivée remplacée");
}

int main() {
    quitterLeJeuRemetANeuf();
    cimetiereDuProprietaire();
    resterEnJeuGardeTout();
    reentreeUneSeuleArrivee();
    auBoutDeLaZone();
    zoneVide();
    arriveeEnJeu();
    autreZoneSansArrivee();
    return 0;
}
