#include "codes/Evenements.hpp"
#include "journal/Journal.hpp"
#include "test/Test.hpp"

static void ajouterNumeroteDansOrdre() {
    Journal journal;
    verifier(journal.ajouter(evenement_refus, -1) == 0, "premier événement : numéro 0");
    verifier(journal.ajouter(evenement_refus, 0) == 1, "deuxième événement : numéro 1");
}

static void ajouterGardeCodeCauseValeurs() {
    Journal journal;
    journal.ajouter(evenement_refus, 4, 1, 2, 3, 5);
    const Evenement& evenement = journal.evenements[0];
    verifier(evenement.code == evenement_refus, "code gardé");
    verifier(evenement.cause == 4, "cause gardée");
    verifier(evenement.a == 1 && evenement.b == 2 && evenement.c == 3 && evenement.d == 5, "valeurs gardées");
}

static void valeursAbsentesAZero() {
    Journal journal;
    journal.ajouter(evenement_refus, -1, 7);
    const Evenement& evenement = journal.evenements[0];
    verifier(evenement.a == 7 && evenement.b == 0 && evenement.c == 0 && evenement.d == 0, "valeurs absentes à 0");
}

static void annulerDepuisNumero() {
    Journal journal;
    journal.ajouter(evenement_refus, -1);
    journal.ajouter(evenement_refus, 0);
    journal.ajouter(evenement_refus, 1);
    journal.annulerDepuis(1);
    verifier(journal.evenements.size() == 1, "événements 1 et suivants annulés");
    verifier(journal.ajouter(evenement_refus, -1) == 1, "numéro 1 redonné après annulation");
}

static void annulerApresFinNeChangeRien() {
    Journal journal;
    journal.ajouter(evenement_refus, -1);
    journal.annulerDepuis(1);
    journal.annulerDepuis(5);
    verifier(journal.evenements.size() == 1, "annuler après fin ne change rien");
}

int main() {
    ajouterNumeroteDansOrdre();
    ajouterGardeCodeCauseValeurs();
    valeursAbsentesAZero();
    annulerDepuisNumero();
    annulerApresFinNeChangeRien();
    return 0;
}
