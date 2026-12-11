#include "actions/JouerTerrain.hpp"
#include "actions/LancerSort.hpp"
#include "codes/Etapes.hpp"
#include "codes/Evenements.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Refus.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

// etatDeDepart : tour 1, joueur 0 actif, phase principale 1, priorité au joueur 0 ; sorts sans coût
static int ours = 0;
static int rituel = 1;
static int ephemereDeBob = 2;
static int terrain = 3;
static int flashDeBob = 4;
static int oursEnJeu = 5;

static std::shared_ptr<const Carte> creatureFlash() {
    Carte carte = *fabriquerCreature(1, 1, {mot_cle_flash});
    return std::make_shared<const Carte>(carte);
}

static Etat avecSorts() {
    Etat etat = etatDeDepart();
    ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_main);
    rituel = ajouterObjet(etat, fabriquerCarte({type_rituel}, ""), 0, zone_main);
    ephemereDeBob = ajouterObjet(etat, fabriquerCarte({type_ephemere}, ""), 1, zone_main);
    terrain = ajouterObjet(etat, fabriquerTerrain(), 0, zone_main);
    flashDeBob = ajouterObjet(etat, creatureFlash(), 1, zone_main);
    oursEnJeu = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    return etat;
}

// sort de Bob déjà sur pile, priorité à Alice
static Etat avecPileNonVide() {
    Etat etat = avecSorts();
    etat.objets[ephemereDeBob].zone = zone_pile;
    etat.pile = {ElementPile{0, element_sort, ephemereDeBob, 1, -1, 0, 0}};
    return etat;
}

static void verifierRefus(const Etat& etat, int joueur, int objet, int refus, const std::string& message) {
    Partie partie(etat);
    Resultat resultat = partie.appliquer(joueur, LancerSort(objet, 0, 0));
    verifier(!resultat.accepte && resultat.refus == refus, message);
    verifier(partie.etat().objets[objet].zone == etat.objets[objet].zone && partie.etat().pile.size() == etat.pile.size(),
             message + " : rien ne bouge");
}

static void creatureLanceeVaSurLaPile() {
    Etat etat = avecSorts();
    etat.passesDePriorite = 1;
    Partie partie(etat);
    Resultat resultat = partie.appliquer(0, LancerSort(ours, 0, 0));
    verifier(resultat.accepte, "créature lancée");
    verifier(partie.etat().objets[ours].zone == zone_pile, "créature dans zone pile");
    verifier(partie.etat().pile.size() == 1, "un élément sur pile");
    const ElementPile& element = partie.etat().pile[0];
    verifier(element.genre == element_sort && element.source == ours && element.controleur == 0 && element.capacite == -1,
             "élément : sort d'Alice");
    verifier(partie.etat().joueurAttendu == 0 && partie.etat().passesDePriorite == 0, "priorité rendue au lanceur, passes à 0");
    const Evenement& evenement = partie.journal().evenements.back();
    verifier(evenement.code == evenement_sort_lance && evenement.a == 0 && evenement.b == ours, "sort lancé noté au journal");
}

static void xEtModeGardes() {
    Etat etat = etatDeDepart();
    int sort = ajouterObjet(etat, fabriquerCarte({type_rituel}, "{X}"), 0, zone_main);
    etat.joueurs[0].mana[couleur_incolore] = 3;
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(sort, 3, 1)).accepte, "X = 3 payé");
    verifier(partie.etat().pile[0].x == 3 && partie.etat().pile[0].mode == 1, "X et mode gardés sur pile");
}

static void ephemereEnReponse() {
    Etat etat = avecSorts();
    etat.objets[ours].zone = zone_pile;
    etat.pile = {ElementPile{0, element_sort, ours, 0, -1, 0, 0}};
    etat.joueurAttendu = 1;
    Partie partie(etat);
    verifier(partie.appliquer(1, LancerSort(ephemereDeBob, 0, 0)).accepte, "éphémère de Bob en réponse, au tour d'Alice");
    verifier(partie.etat().pile.size() == 2 && partie.etat().pile[1].source == ephemereDeBob, "éphémère au sommet");
    verifier(partie.etat().pile[1].id != partie.etat().pile[0].id, "identifiants distincts");
    verifier(partie.etat().joueurAttendu == 1, "Bob garde priorité");
}

static void empileAuDessusDuPlusHaut() {
    Etat etat = avecPileNonVide();
    int second = ajouterObjet(etat, fabriquerCarte({type_ephemere}, ""), 1, zone_main);
    etat.objets[second].zone = zone_pile;
    etat.pile.push_back(ElementPile{1, element_sort, second, 1, -1, 0, 0});
    int troisieme = ajouterObjet(etat, fabriquerCarte({type_ephemere}, ""), 0, zone_main);
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(troisieme, 0, 0)).accepte, "troisième sort lancé");
    verifier(partie.etat().pile.size() == 3 && partie.etat().pile[2].source == troisieme && partie.etat().pile[2].id == 2,
             "posé au-dessus des deux autres");
}

static void flashHorsPhase() {
    Etat etat = avecSorts();
    etat.etape = etape_attaquants;
    etat.joueurAttendu = 1;
    Partie partie(etat);
    verifier(partie.appliquer(1, LancerSort(flashDeBob, 0, 0)).accepte, "créature flash au combat de l'adversaire");
}

static void refusPasTaPriorite() {
    verifierRefus(avecSorts(), 1, ephemereDeBob, refus_pas_ta_priorite, "refus : Bob sans priorité");
}

static void refusPasEnMain() {
    verifierRefus(avecSorts(), 0, oursEnJeu, refus_sort_pas_en_main, "refus : créature déjà en jeu");
    Etat etat = avecSorts();
    etat.joueurAttendu = 0;
    verifierRefus(etat, 0, ephemereDeBob, refus_sort_pas_en_main, "refus : carte de la main adverse");
}

static void refusEstUnTerrain() {
    verifierRefus(avecSorts(), 0, terrain, refus_sort_est_un_terrain, "refus : terrain pas lancé");
}

static void refusPasTonTour() {
    Etat etat = avecSorts();
    etat.joueurAttendu = 1;
    int oursDeBob = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_main);
    verifierRefus(etat, 1, oursDeBob, refus_sort_pas_ton_tour, "refus : créature au tour de l'adversaire");
}

static void refusHorsPhase() {
    Etat etat = avecSorts();
    etat.etape = etape_debut_combat;
    verifierRefus(etat, 0, ours, refus_sort_hors_phase, "refus : créature au combat");
    verifierRefus(etat, 0, rituel, refus_sort_hors_phase, "refus : rituel au combat");
}

static void refusPileNonVide() {
    verifierRefus(avecPileNonVide(), 0, rituel, refus_sort_pile_non_vide, "refus : rituel avec pile non vide");
    verifierRefus(avecPileNonVide(), 0, ours, refus_sort_pile_non_vide, "refus : créature avec pile non vide");
}

static void terrainRefusePileNonVide() {
    Partie partie(avecPileNonVide());
    Resultat resultat = partie.appliquer(0, JouerTerrain(terrain));
    verifier(!resultat.accepte && resultat.refus == refus_terrain_pile_non_vide, "refus : terrain avec pile non vide");
}

int main() {
    creatureLanceeVaSurLaPile();
    xEtModeGardes();
    ephemereEnReponse();
    empileAuDessusDuPlusHaut();
    flashHorsPhase();
    refusPasTaPriorite();
    refusPasEnMain();
    refusEstUnTerrain();
    refusPasTonTour();
    refusHorsPhase();
    refusPileNonVide();
    terrainRefusePileNonVide();
    return 0;
}
