#include "ReglesREGLES.hh"
#include "actions/DeclarerAttaquants.hpp"
#include "actions/PasserPriorite.hpp"
#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "codes/Evenements.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Refus.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "store/Projection.hpp"
#include "test/Test.hpp"

// tour 3 d'Alice (0), étape des attaquants, Alice doit déclarer
static int ours = 0;
static int volant = 1;
static int oursDeBob = 2;
static int terrain = 3;

static Etat aDeclarer() {
    Etat etat = etatDeDepart();
    etat.tour = 3;
    etat.etape = etape_attaquants;
    etat.decisionAttendue = decision_attaquants;
    ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    volant = ajouterObjet(etat, fabriquerCreature(2, 3, {mot_cle_vol, mot_cle_vigilance}), 0, zone_champ_de_bataille);
    oursDeBob = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    terrain = ajouterObjet(etat, fabriquerTerrain(), 0, zone_champ_de_bataille);
    return etat;
}

static void passerDeuxFois(Partie& partie) {
    partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
    partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
}

static void verifierRefus(const Etat& etat, int joueur, const std::vector<Lien>& liens, int refus, const std::string& message) {
    Partie partie(etat);
    Resultat resultat = partie.appliquer(joueur, DeclarerAttaquants(liens));
    verifier(!resultat.accepte && resultat.refus == refus, message);
    verifier(partie.etat().combat.empty() && partie.etat().decisionAttendue == etat.decisionAttendue, message + " : rien déclaré");
}

static void etapeDesAttaquantsDemandeUneDeclaration() {
    Etat etat = aDeclarer();
    etat.etape = etape_debut_combat;
    etat.decisionAttendue = decision_priorite;
    Partie partie(etat);
    passerDeuxFois(partie);
    verifier(partie.etat().etape == etape_attaquants, "étape des attaquants");
    verifier(partie.etat().joueurAttendu == 0 && partie.etat().decisionAttendue == decision_attaquants, "Alice doit déclarer");
}

static void attaquantEngageEtPrioriteAuJoueurActif() {
    Partie partie(aDeclarer());
    Resultat resultat = partie.appliquer(0, DeclarerAttaquants({Lien{ours, 1}}));
    verifier(resultat.accepte, "attaque acceptée");
    const Etat& etat = partie.etat();
    verifier(etat.combat.size() == 1 && etat.combat[0].attaquant == ours && etat.combat[0].joueur == 1, "ours attaque Bob");
    verifier(etat.objets[ours].engage, "attaquant engagé");
    verifier(etat.joueurAttendu == 0 && etat.decisionAttendue == decision_priorite && etat.passesDePriorite == 0, "priorité à Alice");
    const std::vector<Evenement>& evenements = partie.journal().evenements;
    verifier(evenements[evenements.size() - 2].code == evenement_attaque && evenements[evenements.size() - 2].a == ours, "attaque notée");
    verifier(evenements.back().code == evenement_engage && evenements.back().a == ours, "engagement noté");
}

static void vigilanceNEngagePas() {
    Partie partie(aDeclarer());
    verifier(partie.appliquer(0, DeclarerAttaquants({Lien{ours, 1}, Lien{volant, 1}})).accepte, "deux attaquants");
    verifier(partie.etat().combat.size() == 2, "deux attaques");
    verifier(!partie.etat().objets[volant].engage && partie.etat().objets[ours].engage, "vigilance : reste dégagé");
}

static void celeritePermetDAttaquer() {
    Etat etat = aDeclarer();
    int rapide = ajouterObjet(etat, fabriquerCreature(1, 1, {mot_cle_celerite}), 0, zone_champ_de_bataille);
    etat.objets[rapide].arriveAuTour = 3;
    Partie partie(etat);
    verifier(partie.appliquer(0, DeclarerAttaquants({Lien{rapide, 1}})).accepte, "célérité : attaque le tour de son arrivée");
}

static void sansAttaquantCombatSaute() {
    Partie partie(aDeclarer());
    verifier(partie.appliquer(0, DeclarerAttaquants({})).accepte, "aucun attaquant");
    verifier(partie.etat().decisionAttendue == decision_priorite, "priorité dans l'étape des attaquants");
    passerDeuxFois(partie);
    verifier(partie.etat().etape == etape_fin_combat, "ni bloqueurs ni dégâts");
}

static void combatEffaceALaFinDuCombat() {
    Partie partie(aDeclarer());
    partie.appliquer(0, DeclarerAttaquants({Lien{ours, 1}}));
    passerDeuxFois(partie);
    verifier(partie.etat().etape == etape_bloqueurs && partie.etat().combat.size() == 1, "étape des bloqueurs, combat en cours");
    Etat etat = partie.etat();
    etat.etape = etape_fin_combat;
    etat.joueurAttendu = 0;
    etat.decisionAttendue = decision_priorite;
    Partie fin(etat);
    passerDeuxFois(fin);
    verifier(fin.etat().etape == etape_principale_2 && fin.etat().combat.empty(), "phase principale 2 : combat effacé");
}

static void attaquantQuiQuitteLeJeuSortDuCombat() {
    Etat etat = aDeclarer();
    etat.combat = {Attaque{ours, 1}};
    Journal journal;
    Hasard hasard(1);
    Relecture relecture(etat);
    chr::Shared_obj<REGLES> store = REGLES::create(journal, hasard, relecture);
    projeter(etat, *store);
    store->deplacer(ours, zone_cimetiere);
    store->relire();
    verifier(relecture.etat().combat.empty(), "attaquant mort : retiré du combat");
}

static void refusPasTaDecision() {
    verifierRefus(aDeclarer(), 1, {Lien{oursDeBob, 0}}, refus_pas_ta_decision, "refus : Bob ne déclare pas au tour d'Alice");
    verifierRefus(aDeclarer(), 1, {}, refus_pas_ta_decision, "refus : déclaration vide de Bob");
    Etat priorite = aDeclarer();
    priorite.decisionAttendue = decision_priorite;
    verifierRefus(priorite, 0, {Lien{ours, 1}}, refus_pas_ta_decision, "refus : déclaration hors de la décision");
}

static void refusDejaDeclare() {
    verifierRefus(aDeclarer(), 0, {Lien{ours, 1}, Lien{ours, 1}}, refus_attaquant_deja_declare, "refus : même attaquant deux fois");
}

static void refusCibleInvalide() {
    verifierRefus(aDeclarer(), 0, {Lien{ours, 0}}, refus_attaque_cible_invalide, "refus : Alice s'attaque elle-même");
}

static void refusAttaquantInvalide() {
    verifierRefus(aDeclarer(), 0, {Lien{oursDeBob, 1}}, refus_attaquant_invalide, "refus : créature de Bob");
    verifierRefus(aDeclarer(), 0, {Lien{terrain, 1}}, refus_attaquant_invalide, "refus : terrain");
    Etat etat = aDeclarer();
    int enMain = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_main);
    verifierRefus(etat, 0, {Lien{enMain, 1}}, refus_attaquant_invalide, "refus : créature en main");
}

static void refusMalDInvocation() {
    Etat etat = aDeclarer();
    etat.objets[ours].arriveAuTour = 3;
    verifierRefus(etat, 0, {Lien{ours, 1}}, refus_attaquant_mal_d_invocation, "refus : mal d'invocation");
}

static void refusEngage() {
    Etat etat = aDeclarer();
    etat.objets[ours].engage = true;
    verifierRefus(etat, 0, {Lien{ours, 1}}, refus_attaquant_engage, "refus : créature engagée");
}

static void refusDefenseur() {
    Etat etat = aDeclarer();
    int mur = ajouterObjet(etat, fabriquerCreature(0, 4, {mot_cle_defenseur}), 0, zone_champ_de_bataille);
    verifierRefus(etat, 0, {Lien{mur, 1}}, refus_attaquant_defenseur, "refus : défenseur");
    verifierRefus(etat, 0, {Lien{ours, 1}, Lien{mur, 1}}, refus_attaquant_defenseur, "refus : un attaquant invalide refuse tout");
}

int main() {
    etapeDesAttaquantsDemandeUneDeclaration();
    attaquantEngageEtPrioriteAuJoueurActif();
    vigilanceNEngagePas();
    celeritePermetDAttaquer();
    sansAttaquantCombatSaute();
    combatEffaceALaFinDuCombat();
    attaquantQuiQuitteLeJeuSortDuCombat();
    refusPasTaDecision();
    refusDejaDeclare();
    refusCibleInvalide();
    refusAttaquantInvalide();
    refusMalDInvocation();
    refusEngage();
    refusDefenseur();
    return 0;
}
