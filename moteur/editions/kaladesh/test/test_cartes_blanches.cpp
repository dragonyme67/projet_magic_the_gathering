// un test par carte blanche, avec la vraie carte
#include "actions/DeclarerAttaquants.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Refus.hpp"
#include "editions/kaladesh/test/Scenario.hpp"

// --- 1 Acrobatic Maneuver

// exilée puis revenue : nouvelle arrivée, dégâts et marqueurs perdus, sous le contrôle d'Alice ; Alice pioche
static void acrobaticManeuverFaitRevenir() {
    Etat etat = depart();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    etat.objets[ours].arriveAuTour = 1;
    etat.objets[ours].degatsMarques = 1;
    etat.objets[ours].compteurs = {Compteur{1, 1, 1}};
    int sort = ajouterObjet(etat, carteDuSet("Acrobatic Maneuver"), 0, zone_main);
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(sort, 0, 0, {}, {Cible{false, ours}})).accepte, "lancée sur sa créature");
    toutResoudre(partie);
    const Objet& revenu = partie.etat().objets[ours];
    verifier(revenu.zone == zone_champ_de_bataille && revenu.controleur == 0, "revenue sous le contrôle d'Alice");
    verifier(revenu.arriveAuTour == 3 && partie.caracteristiques()[ours].malDInvocation, "nouvelle arrivée : mal d'invocation");
    verifier(revenu.degatsMarques == 0 && revenu.compteurs.empty(), "dégâts et marqueurs perdus");
    verifier(partie.etat().dans(0, zone_main).size() == 1, "Alice a pioché");
}

// la capacité « when this creature enters » se déclenche au retour
static void acrobaticManeuverRedeclencheLArrivee() {
    Etat etat = depart();
    int sage = ajouterObjet(etat, carteDuSet("Sage of Shaila's Claim"), 0, zone_champ_de_bataille);
    etat.objets[sage].arriveAuTour = 1;
    int sort = ajouterObjet(etat, carteDuSet("Acrobatic Maneuver"), 0, zone_main);
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(sort, 0, 0, {}, {Cible{false, sage}})).accepte, "lancée sur Sage of Shaila's Claim");
    toutResoudre(partie);
    verifier(partie.etat().joueurs[0].energie == 3, "arrivée de nouveau : {E}{E}{E}");
}

// « target creature you control » : la créature de Bob est refusée
static void acrobaticManeuverRefuseLaCreatureAdverse() {
    Etat etat = depart();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    int sort = ajouterObjet(etat, carteDuSet("Acrobatic Maneuver"), 0, zone_main);
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(sort, 0, 0, {}, {Cible{false, ours}})).refus == refus_cible_controleur, "créature de Bob refusée");
}

// --- 11 Consul's Shieldguard, 12 Eddytrail Hawk : même capacité, mot-clé différent

// attaque avec un ours ; cible : seulement l'autre attaquant ; puis « you may pay {E} »
static Partie donneurAttaque(const std::string& nom, int& ours) {
    Etat etat = departAttaque(1);
    int donneur = ajouterAttaquant(etat, carteDuSet(nom));
    ours = ajouterAttaquant(etat, fabriquerCreature(2, 2, {}));
    ajouterAttaquant(etat, fabriquerCreature(1, 1, {}));
    Partie partie(etat);
    verifier(partie.appliquer(0, DeclarerAttaquants({Lien{donneur, 1}, Lien{ours, 1}})).accepte, nom + " attaque");
    const ChoixEnAttente& choix = partie.etat().choix;
    verifier(choix.genre == choix_cible && choix.options == std::vector<int>{ours}, nom + " : ni lui-même, ni créature restée derrière");
    verifier(partie.appliquer(0, Choisir({ours})).accepte, "cible choisie");
    toutResoudre(partie);
    verifier(questionPosee(partie), nom + " : question");
    return partie;
}

static void donneurDeMotCle(const std::string& nom, int motCle) {
    int ours = 0;
    Partie paie = donneurAttaque(nom, ours);
    verifier(paie.appliquer(0, Choisir({1})).accepte, "oui");
    toutResoudre(paie);
    verifier(paie.etat().joueurs[0].energie == 0 && paie.caracteristiques()[ours].motsCles == std::vector<int>{motCle}, nom + " : payé, mot-clé donné");
    Partie refuse = donneurAttaque(nom, ours);
    verifier(refuse.appliquer(0, Choisir({0})).accepte, "non");
    toutResoudre(refuse);
    verifier(refuse.etat().joueurs[0].energie == 1 && refuse.caracteristiques()[ours].motsCles.empty(), nom + " : refusé, rien");
}

// --- 31 Thriving Ibex

static Partie ibexAttaque(int energie, int& ibex) {
    Etat etat = departAttaque(energie);
    ibex = ajouterAttaquant(etat, carteDuSet("Thriving Ibex"));
    Partie partie(etat);
    verifier(partie.appliquer(0, DeclarerAttaquants({Lien{ibex, 1}})).accepte, "Ibex attaque");
    toutResoudre(partie);
    return partie;
}

static void thrivingIbexPaie() {
    int ibex = 0;
    Partie partie = ibexAttaque(2, ibex);
    verifier(questionPosee(partie), "Ibex : question");
    verifier(partie.appliquer(0, Choisir({1})).accepte, "oui");
    toutResoudre(partie);
    const std::vector<Compteur>& compteurs = partie.etat().objets[ibex].compteurs;
    verifier(partie.etat().joueurs[0].energie == 0, "{E}{E} payés");
    verifier(compteurs.size() == 1 && compteurs[0].nombre == 1, "un marqueur +1/+1");
}

static void thrivingIbexRefuse() {
    int ibex = 0;
    Partie partie = ibexAttaque(2, ibex);
    verifier(partie.appliquer(0, Choisir({0})).accepte, "non");
    toutResoudre(partie);
    verifier(partie.etat().joueurs[0].energie == 2 && partie.etat().objets[ibex].compteurs.empty(), "rien payé, pas de marqueur");
}

static void thrivingIbexSansAssezDEnergie() {
    int ibex = 0;
    Partie partie = ibexAttaque(1, ibex);
    verifier(partie.etat().pile.empty() && !questionPosee(partie), "capacité résolue sans question");
    verifier(partie.etat().joueurs[0].energie == 1 && partie.etat().objets[ibex].compteurs.empty(), "énergie gardée, pas de marqueur");
}

// --- 35 Wispweaver Angel

// l'ange arrive ; sa capacité attend sa cible : seulement l'autre créature d'Alice (« another »)
static Partie angeArrive(int& ours) {
    Etat etat = depart();
    ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    etat.objets[ours].arriveAuTour = 1;
    etat.objets[ours].degatsMarques = 1;
    int ange = ajouterObjet(etat, carteDuSet("Wispweaver Angel"), 0, zone_main);
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(ange, 0, 0)).accepte, "ange lancé");
    toutResoudre(partie);
    const ChoixEnAttente& choix = partie.etat().choix;
    verifier(choix.genre == choix_cible && choix.options.size() == 1 && choix.options[0] == ours, "cible : l'autre créature, pas l'ange");
    verifier(partie.appliquer(0, Choisir({ours})).accepte, "cible choisie");
    toutResoudre(partie);
    verifier(partie.etat().choix.genre == choix_oui_non, "« you may » : question");
    return partie;
}

static void wispweaverAngelFaitRevenir() {
    int ours = 0;
    Partie partie = angeArrive(ours);
    verifier(partie.appliquer(0, Choisir({1})).accepte, "oui");
    toutResoudre(partie);
    const Objet& revenu = partie.etat().objets[ours];
    verifier(revenu.zone == zone_champ_de_bataille && revenu.arriveAuTour == 3 && revenu.degatsMarques == 0, "exilée puis revenue");
}

// « non » : rien n'est exilé, donc rien ne revient ; dégâts gardés
static void wispweaverAngelRefuse() {
    int ours = 0;
    Partie partie = angeArrive(ours);
    verifier(partie.appliquer(0, Choisir({0})).accepte, "non");
    toutResoudre(partie);
    const Objet& reste = partie.etat().objets[ours];
    verifier(reste.zone == zone_champ_de_bataille && reste.arriveAuTour == 1 && reste.degatsMarques == 1, "pas touchée");
}

int main() {
    acrobaticManeuverFaitRevenir();
    acrobaticManeuverRedeclencheLArrivee();
    acrobaticManeuverRefuseLaCreatureAdverse();
    donneurDeMotCle("Consul's Shieldguard", mot_cle_indestructible);
    donneurDeMotCle("Eddytrail Hawk", mot_cle_vol);
    thrivingIbexPaie();
    thrivingIbexRefuse();
    thrivingIbexSansAssezDEnergie();
    wispweaverAngelFaitRevenir();
    wispweaverAngelRefuse();
    return 0;
}
