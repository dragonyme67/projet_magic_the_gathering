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

int main() {
    auBoutDeLaZone();
    zoneVide();
    arriveeEnJeu();
    autreZoneSansArrivee();
    return 0;
}
