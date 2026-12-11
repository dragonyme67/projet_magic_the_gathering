#include "actions/JouerTerrain.hpp"
#include "actions/PasserPriorite.hpp"
#include "codes/Etapes.hpp"
#include "codes/Evenements.hpp"
#include "codes/Refus.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

// etatDeDepart : tour 1, joueur 0 actif, phase principale 1, priorité au joueur 0
static int terrainDAlice = 0;
static int terrainDeBob = 1;
static int creatureDAlice = 2;
static int permanentDAlice = 3;

static Etat avecTerrains() {
    Etat etat = etatDeDepart();
    terrainDAlice = ajouterObjet(etat, fabriquerTerrain(), 0, zone_main);
    terrainDeBob = ajouterObjet(etat, fabriquerTerrain(), 1, zone_main);
    creatureDAlice = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_main);
    permanentDAlice = ajouterObjet(etat, fabriquerTerrain(), 0, zone_champ_de_bataille);
    etat.objets[permanentDAlice].position = 3;
    return etat;
}

static void verifierRefus(const Etat& etat, int joueur, int objet, int refus, const std::string& message) {
    Partie partie(etat);
    Resultat resultat = partie.appliquer(joueur, JouerTerrain(objet));
    verifier(!resultat.accepte && resultat.refus == refus, message);
    verifier(partie.etat().objets[objet].zone == etat.objets[objet].zone, message + " : carte pas déplacée");
}

static void terrainJoueArriveEnJeu() {
    Partie partie(avecTerrains());
    Resultat resultat = partie.appliquer(0, JouerTerrain(terrainDAlice));
    verifier(resultat.accepte, "terrain joué");
    const Objet& terrain = partie.etat().objets[terrainDAlice];
    verifier(terrain.zone == zone_champ_de_bataille && terrain.controleur == 0, "terrain sur champ de bataille d'Alice");
    verifier(terrain.position == 4, "terrain après permanents déjà en jeu");
    verifier(terrain.arriveAuTour == 1, "arrivé au tour 1");
    verifier(partie.etat().joueurs[0].terrainsJoues == 1, "un terrain joué ce tour");
    verifier(partie.etat().joueurAttendu == 0, "Alice garde la priorité");
    const Evenement& evenement = partie.journal().evenements.back();
    verifier(evenement.code == evenement_terrain_joue && evenement.a == 0 && evenement.b == terrainDAlice, "terrain joué noté au journal");
}

static void phasePrincipale2Permise() {
    Etat etat = avecTerrains();
    etat.etape = etape_principale_2;
    Partie partie(etat);
    verifier(partie.appliquer(0, JouerTerrain(terrainDAlice)).accepte, "terrain joué en phase principale 2");
}

static void passesRepartentAZero() {
    Etat etat = avecTerrains();
    etat.passesDePriorite = 1;
    Partie partie(etat);
    partie.appliquer(0, JouerTerrain(terrainDAlice));
    verifier(partie.etat().passesDePriorite == 0, "terrain joué : passes à 0");
}

static void refusPasTaPriorite() {
    Etat etat = avecTerrains();
    verifierRefus(etat, 1, terrainDeBob, refus_pas_ta_priorite, "refus : Bob sans priorité");
}

static void refusPasTonTour() {
    Etat etat = avecTerrains();
    etat.joueurAttendu = 1;
    verifierRefus(etat, 1, terrainDeBob, refus_terrain_pas_ton_tour, "refus : Bob a priorité mais pas son tour");
}

static void refusHorsPhase() {
    Etat etat = avecTerrains();
    etat.etape = etape_debut_combat;
    verifierRefus(etat, 0, terrainDAlice, refus_terrain_hors_phase, "refus : hors phase principale");
}

static void refusPasEnMain() {
    Etat etat = avecTerrains();
    verifierRefus(etat, 0, permanentDAlice, refus_terrain_pas_en_main, "refus : terrain déjà en jeu");
    verifierRefus(etat, 0, terrainDeBob, refus_terrain_pas_en_main, "refus : terrain dans main de l'adversaire");
}

static void refusPasUnTerrain() {
    verifierRefus(avecTerrains(), 0, creatureDAlice, refus_terrain_pas_un_terrain, "refus : créature n'est pas un terrain");
}

static void refusDejaJoue() {
    Etat etat = avecTerrains();
    int second = ajouterObjet(etat, fabriquerTerrain(), 0, zone_main);
    Partie partie(etat);
    partie.appliquer(0, JouerTerrain(terrainDAlice));
    Resultat resultat = partie.appliquer(0, JouerTerrain(second));
    verifier(!resultat.accepte && resultat.refus == refus_terrain_deja_joue, "refus : second terrain du tour");
    verifier(partie.etat().objets[second].zone == zone_main, "second terrain reste en main");
}

static void remisAZeroAuTourSuivant() {
    Etat etat = avecTerrains();
    etat.etape = etape_fin;
    etat.joueurs[0].terrainsJoues = 1;
    Partie partie(etat);
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().tour == 2 && partie.etat().joueurs[0].terrainsJoues == 0, "tour suivant : terrains joués à 0");
}

int main() {
    terrainJoueArriveEnJeu();
    phasePrincipale2Permise();
    passesRepartentAZero();
    refusPasTaPriorite();
    refusPasTonTour();
    refusHorsPhase();
    refusPasEnMain();
    refusPasUnTerrain();
    refusDejaJoue();
    remisAZeroAuTourSuivant();
    return 0;
}
