#include "actions/PasserPriorite.hpp"
#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "codes/Evenements.hpp"
#include "codes/Refus.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

// etatDeDepart : tour 1, phase principale 1, priorité au joueur 0

static void passerDonneLaPrioriteALAdversaire() {
    Partie partie(etatDeDepart());
    Resultat resultat = partie.appliquer(0, PasserPriorite());
    verifier(resultat.accepte, "passe acceptée");
    verifier(partie.etat().joueurAttendu == 1 && partie.etat().decisionAttendue == decision_priorite, "priorité à l'adversaire");
    verifier(partie.etat().passesDePriorite == 1, "une passe");
    verifier(partie.etat().etape == etape_principale_1, "même étape");
    const Evenement& passe = partie.journal().evenements.back();
    verifier(passe.code == evenement_passe && passe.a == 0, "passe notée au journal");
}

static void deuxPassesAvancentDUneEtape() {
    Partie partie(etatDeDepart());
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().etape == etape_debut_combat, "deux passes : étape suivante");
    verifier(partie.etat().joueurAttendu == 0 && partie.etat().passesDePriorite == 0, "priorité au joueur actif, passes à 0");
    const std::vector<Evenement>& evenements = partie.journal().evenements;
    verifier(evenements.size() == 3, "journal : passe, passe, étape");
    verifier(evenements[2].code == evenement_etape && evenements[2].a == etape_debut_combat && evenements[2].b == 1, "nouvelle étape notée");
    verifier(evenements[2].cause == 1, "nouvelle étape causée par seconde passe");
}

static void pasTaPriorite() {
    Partie partie(etatDeDepart());
    Resultat resultat = partie.appliquer(1, PasserPriorite());
    verifier(!resultat.accepte && resultat.refus == refus_pas_ta_priorite, "refus : pas ta priorité");
    verifier(partie.etat().joueurAttendu == 0 && partie.etat().passesDePriorite == 0, "refus : rien ne change");
}

static void pasDePrioriteSiAutreDecisionAttendue() {
    Etat etat = etatDeDepart();
    etat.decisionAttendue = decision_attaquants;
    Partie partie(etat);
    Resultat resultat = partie.appliquer(0, PasserPriorite());
    verifier(!resultat.accepte && resultat.refus == refus_pas_ta_priorite, "refus : autre décision attendue que priorité");
}

int main() {
    passerDonneLaPrioriteALAdversaire();
    deuxPassesAvancentDUneEtape();
    pasTaPriorite();
    pasDePrioriteSiAutreDecisionAttendue();
    return 0;
}
