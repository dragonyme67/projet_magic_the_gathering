// sorts contrecarrés ou lancés par un effet, changements de contrôle, copies, exil temporaire
#include "codes/Refus.hpp"
#include "codes/Types.hpp"
#include "editions/kaladesh/test/Scenario.hpp"

static void finirLeTour(Partie& partie) {
    const int tour = partie.etat().tour;
    for (int passe = 0; passe < 60 && partie.etat().tour == tour; passe++) {
        neRienFaire(partie);
    }
}

static void revolutionaryRebuffContreSaufPaiement() {
    for (int reponse : {1, 0}) {
        Etat etat = depart();
        int sort = ajouterObjet(etat, fabriquerCarte({type_creature}, "{R}"), 0, zone_main);
        int contre = ajouterObjet(etat, carteDuSet("Revolutionary Rebuff"), 0, zone_main);
        Partie partie(etat);
        verifier(lancer(partie, sort).accepte, "créature lancée");
        verifier(lancer(partie, contre, {Cible{false, sort}}).accepte, "visée sur la pile");
        partie.appliquer(0, PasserPriorite());
        partie.appliquer(1, PasserPriorite());
        verifier(partie.etat().choix.joueur == 0 && questionPosee(partie), "son contrôleur paie ou non");
        partie.appliquer(0, Choisir({reponse}));
        verifier(partie.etat().objets[sort].zone == (reponse == 1 ? zone_pile : zone_cimetiere), reponse == 1 ? "payé : reste sur la pile" : "pas payé : contrecarré");
    }
}

static void ceremoniousRejectionNeViseQuIncolore() {
    Etat etat = depart();
    int sort = ajouterObjet(etat, fabriquerCarte({type_creature}, "{R}"), 0, zone_main);
    int contre = ajouterObjet(etat, carteDuSet("Ceremonious Rejection"), 0, zone_main);
    Partie partie(etat);
    lancer(partie, sort);
    verifier(lancer(partie, contre, {Cible{false, sort}}).refus == refus_cible_critere, "sort rouge refusé");
}

static void torrentialGearhulkRelanceGratuitement() {
    Etat etat = depart();
    int eclair = ajouterObjet(etat, carteDuSet("Built to Last"), 0, zone_cimetiere);
    int gearhulk = ajouterObjet(etat, carteDuSet("Torrential Gearhulk"), 0, zone_main);
    Partie partie(etat);
    verifier(lancer(partie, gearhulk).accepte, "lancé");
    toutResoudre(partie);
    repondre(partie, {eclair}, "éphémère visé");
    repondre(partie, {1}, "relancé");
    repondre(partie, {gearhulk}, "cible du sort relancé");
    verifier(partie.caracteristiques()[gearhulk].force == 7, "+2/+2");
    verifier(partie.etat().objets[eclair].zone == zone_exil, "exilé ensuite");
}

static void fairgroundsWardenRendLaCreature() {
    Etat etat = depart();
    int ours = ajouterEnJeu(etat, fabriquerCreature(2, 2, {}), 1);
    int gardien = ajouterObjet(etat, carteDuSet("Fairgrounds Warden"), 0, zone_main);
    int mort = ajouterObjet(etat, carteDuSet("Tidy Conclusion"), 0, zone_main);
    Partie partie(etat);
    lancer(partie, gardien);
    toutResoudre(partie);
    if (partie.etat().choix.genre == choix_cible) repondre(partie, {ours}, "cible");
    verifier(partie.etat().objets[ours].zone == zone_exil, "exilée");
    verifier(lancer(partie, mort, {Cible{false, gardien}}).accepte, "gardien visé");
    toutResoudre(partie);
    verifier(partie.etat().objets[ours].zone == zone_champ_de_bataille && partie.etat().objets[ours].controleur == 1, "rendue à Bob");
}

static void hijackEmprunteJusquALaFinDuTour() {
    Etat etat = depart();
    int ours = ajouterEnJeu(etat, fabriquerCreature(2, 2, {}), 1);
    etat.objets[ours].engage = true;
    ajouterObjet(etat, fabriquerTerrain(), 1, zone_bibliotheque);
    int sort = ajouterObjet(etat, carteDuSet("Hijack"), 0, zone_main);
    Partie partie(etat);
    lancer(partie, sort, {Cible{false, ours}});
    toutResoudre(partie);
    verifier(partie.etat().objets[ours].controleur == 0 && !partie.etat().objets[ours].engage, "à Alice, dégagée");
    verifier(!partie.caracteristiques()[ours].malDInvocation, "célérité");
    finirLeTour(partie);
    verifier(partie.etat().objets[ours].controleur == 1, "rendue à la fin du tour");
}

static void shrewdNegotiationEchange() {
    Etat etat = depart();
    int sien = ajouterEnJeu(etat, fabriquerCarte({type_artefact}, "{1}"));
    int ours = ajouterEnJeu(etat, fabriquerCreature(2, 2, {}), 1);
    int sort = ajouterObjet(etat, carteDuSet("Shrewd Negotiation"), 0, zone_main);
    Partie partie(etat);
    verifier(lancer(partie, sort, {Cible{false, sien}, Cible{false, ours}}).accepte, "lancé");
    toutResoudre(partie);
    verifier(partie.etat().objets[sien].controleur == 1 && partie.etat().objets[ours].controleur == 0, "échangés");
}

static void saheelisArtistryCopie() {
    Etat etat = depart();
    int ours = ajouterEnJeu(etat, fabriquerCreature(3, 3, {}), 1);
    int sort = ajouterObjet(etat, carteDuSet("Saheeli's Artistry"), 0, zone_main);
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(sort, 0, 1, {}, {Cible{false, ours}})).accepte, "mode créature");
    toutResoudre(partie);
    const int copie = partie.etat().objets.size() - 1;
    verifier(partie.etat().objets[copie].zone == zone_champ_de_bataille && partie.etat().objets[copie].controleur == 0, "copie chez Alice");
    verifier(partie.caracteristiques()[copie].force == 3, "même force");
}

static void huntTheWeakFaitCombattre() {
    Etat etat = depart();
    int sienne = ajouterEnJeu(etat, fabriquerCreature(2, 2, {}));
    int adverse = ajouterEnJeu(etat, fabriquerCreature(2, 3, {}), 1);
    int sort = ajouterObjet(etat, carteDuSet("Hunt the Weak"), 0, zone_main);
    Partie partie(etat);
    lancer(partie, sort, {Cible{false, sienne}, Cible{false, adverse}});
    toutResoudre(partie);
    verifier(partie.etat().objets[adverse].zone == zone_cimetiere && partie.etat().objets[sienne].degatsMarques == 2, "3/3 contre 2/3");
}

int main() {
    revolutionaryRebuffContreSaufPaiement();
    ceremoniousRejectionNeViseQuIncolore();
    torrentialGearhulkRelanceGratuitement();
    fairgroundsWardenRendLaCreature();
    hijackEmprunteJusquALaFinDuTour();
    shrewdNegotiationEchange();
    saheelisArtistryCopie();
    huntTheWeakFaitCombattre();
    return 0;
}
