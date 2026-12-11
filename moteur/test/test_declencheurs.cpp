#include "actions/Choisir.hpp"
#include "actions/DeclarerAttaquants.hpp"
#include "actions/LancerSort.hpp"
#include "actions/PasserPriorite.hpp"
#include "cartes/CapaciteDeclenchee.hpp"
#include "cartes/LectureCapacites.hpp"
#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static std::shared_ptr<const Carte> creature(const std::string& texte, int force = 2, int endurance = 2) {
    Carte carte;
    carte.types = {type_creature};
    carte.force = force;
    carte.endurance = endurance;
    lireTexte(carte, texte);
    verifier(carte.lignesNonLues.empty() && carte.capacites.size() == 1, "lu : " + texte);
    return std::make_shared<const Carte>(carte);
}

static void passerDeux(Partie& partie) {
    partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
    partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
}

static Partie lancerEtResoudre(const Etat& etat, int sort, std::vector<Cible> cibles = {}) {
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(sort, 0, 0, {}, cibles)).accepte, "lancé");
    passerDeux(partie);
    return partie;
}

// 603.3 : arrive en jeu → sur la pile quand Alice reçoit la priorité ; résolu après deux passes
static void arriveeEnJeu() {
    Etat etat = etatDeDepart();
    int lutin = ajouterObjet(etat, creature("When this creature enters, you get {E}{E}."), 0, zone_main);
    Partie partie = lancerEtResoudre(etat, lutin);
    verifier(partie.etat().pile.size() == 1 && partie.etat().pile[0].genre == element_capacite_declenchee && partie.etat().pile[0].source == lutin,
             "capacité sur la pile");
    verifier(partie.etat().declencheurs.empty() && partie.etat().joueurAttendu == 0, "plus en attente, priorité à Alice");
    passerDeux(partie);
    verifier(partie.etat().pile.empty() && partie.etat().joueurs[0].energie == 2, "2 énergie");
}

static void meurt() {
    Etat etat = etatDeDepart();
    int martyr = ajouterObjet(etat, creature("When this creature dies, you gain 2 life."), 1, zone_champ_de_bataille);
    int sort = ajouterObjet(etat, fabriquerSort(type_ephemere, "", "Destroy target creature."), 0, zone_main);
    Partie partie = lancerEtResoudre(etat, sort, {Cible{false, martyr}});
    verifier(partie.etat().pile.size() == 1 && partie.etat().pile[0].controleur == 1, "capacité de Bob, depuis le cimetière");
    passerDeux(partie);
    verifier(partie.etat().joueurs[1].vie == 22, "Bob gagne 2 PV");
}

static void attaque() {
    Etat etat = etatDeDepart();
    etat.tour = 3;
    etat.etape = etape_attaquants;
    etat.decisionAttendue = decision_attaquants;
    int furieux = ajouterObjet(etat, creature("Whenever this creature attacks, it gets +2/+0 until end of turn."), 0, zone_champ_de_bataille);
    Partie partie(etat);
    verifier(partie.appliquer(0, DeclarerAttaquants({Lien{furieux, 1}})).accepte, "attaque");
    verifier(partie.etat().pile.size() == 1, "déclenchée à l'attaque");
    passerDeux(partie);
    verifier(projeterPuisRelire(partie.etat()).caracteristiques()[furieux].force == 4, "+2/+0");
}

// fin du tour de Bob → entretien d'Alice
static void entretien() {
    Etat etat = etatDeDepart();
    etat.joueurActif = 1;
    etat.joueurAttendu = 1;
    etat.etape = etape_fin;
    int fidele = ajouterObjet(etat, creature("At the beginning of your upkeep, you gain 1 life."), 0, zone_champ_de_bataille);
    ajouterObjet(etat, creature("At the beginning of your upkeep, you gain 1 life."), 1, zone_champ_de_bataille);
    Partie partie(etat);
    passerDeux(partie);
    verifier(partie.etat().etape == etape_entretien && partie.etat().pile.size() == 1 && partie.etat().pile[0].source == fidele, "seule celle d'Alice");
    passerDeux(partie);
    verifier(partie.etat().joueurs[0].vie == 21 && partie.etat().joueurs[1].vie == 20, "Alice gagne 1 PV");
}

// 603.3b : APNAP, celle du joueur actif en dessous
static void apnap() {
    Etat etat = etatDeDepart();
    int deAlice = ajouterObjet(etat, creature("Whenever another creature dies, you gain 1 life."), 0, zone_champ_de_bataille);
    int deBob = ajouterObjet(etat, creature("Whenever another creature dies, you gain 1 life."), 1, zone_champ_de_bataille);
    int victime = ajouterObjet(etat, fabriquerCreature(1, 1, {}), 1, zone_champ_de_bataille);
    int sort = ajouterObjet(etat, fabriquerSort(type_ephemere, "", "Destroy target creature."), 0, zone_main);
    Partie partie = lancerEtResoudre(etat, sort, {Cible{false, victime}});
    const std::vector<ElementPile>& pile = partie.etat().pile;
    verifier(pile.size() == 2 && pile[0].source == deAlice && pile[1].source == deBob, "Alice dessous, Bob dessus");
}

static void lancerUnSort() {
    Etat etat = etatDeDepart();
    ajouterObjet(etat, creature("Whenever you cast an instant or sorcery spell, you get {E}."), 0, zone_champ_de_bataille);
    int sort = ajouterObjet(etat, fabriquerSort(type_ephemere, "", "You gain 1 life."), 0, zone_main);
    Partie partie(etat);
    partie.appliquer(0, LancerSort(sort, 0, 0));
    verifier(partie.etat().pile.size() == 2 && partie.etat().pile[1].genre == element_capacite_declenchee, "au-dessus du sort");
    passerDeux(partie);
    verifier(partie.etat().joueurs[0].energie == 1 && partie.etat().pile.size() == 1, "énergie d'abord, sort encore sur la pile");
}

// 603.3d : cible choisie par une question ; sans cible légale, rien
static void cibleChoisie() {
    Etat etat = etatDeDepart();
    int adverse = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    int geolier = ajouterObjet(etat, creature("When this creature enters, tap target creature you don't control."), 0, zone_main);
    Etat sansCible = etat;
    Partie partie = lancerEtResoudre(etat, geolier);
    const ChoixEnAttente& choix = partie.etat().choix;
    verifier(choix.genre == choix_cible && choix.joueur == 0 && choix.capacite == 0 && choix.options.size() == 1 && choix.options[0] == adverse,
             "question : la créature de Bob");
    verifier(!partie.essayer(0, Choisir({geolier})).accepte, "refus : pas une option");
    verifier(partie.appliquer(0, Choisir({adverse})).accepte && partie.etat().pile.size() == 1 && partie.etat().pile[0].cibles.size() == 1, "posée avec sa cible");
    passerDeux(partie);
    verifier(partie.etat().objets[adverse].engage, "créature de Bob engagée");

    sansCible.objets[adverse].zone = zone_cimetiere;
    Partie vide = lancerEtResoudre(sansCible, geolier);
    verifier(vide.etat().choix.joueur == -1 && vide.etat().pile.empty() && vide.etat().declencheurs.empty(), "603.3d : retirée");
}

int main() {
    arriveeEnJeu();
    meurt();
    attaque();
    entretien();
    apnap();
    lancerUnSort();
    cibleChoisie();
    return 0;
}
