#include "actions/LancerSort.hpp"
#include "codes/Couleurs.hpp"
#include "codes/Refus.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

// etatDeDepart : tour 1, joueur 0 actif, phase principale 1, priorité au joueur 0 ; réserve : blanc, bleu, noir, rouge, vert, incolore
static Etat avecSort(const std::string& cout, const std::vector<int>& reserve, int& sort) {
    Etat etat = etatDeDepart();
    sort = ajouterObjet(etat, fabriquerCarte({type_creature}, cout), 0, zone_main);
    etat.joueurs[0].mana = reserve;
    return etat;
}

static std::vector<int> reserveApres(const std::string& cout, const std::vector<int>& reserve, int x,
                                     const std::vector<int>& paiement = {}) {
    int sort = 0;
    Partie partie(avecSort(cout, reserve, sort));
    Resultat resultat = partie.appliquer(0, LancerSort(sort, x, 0, paiement));
    verifier(resultat.accepte, "coût " + cout + " payé");
    return partie.etat().joueurs[0].mana;
}

static void verifierManque(const std::string& cout, const std::vector<int>& reserve, int x, int manque) {
    int sort = 0;
    Etat etat = avecSort(cout, reserve, sort);
    Partie partie(etat);
    Resultat resultat = partie.appliquer(0, LancerSort(sort, x, 0));
    verifier(!resultat.accepte && resultat.refus == refus_mana_insuffisant, "refus : " + cout + " pas payé");
    verifier(resultat.valeurDuRefus == manque, cout + " : manque " + std::to_string(manque));
    verifier(partie.etat().joueurs[0].mana == reserve, cout + " : réserve inchangée");
    verifier(partie.etat().objets[sort].zone == zone_main, cout + " : sort resté en main");
}

static void couleursPayees() {
    verifier(reserveApres("{W}{W}", {3, 0, 0, 0, 0, 0}, 0) == std::vector<int>{1, 0, 0, 0, 0, 0}, "deux blancs pris");
    verifier(reserveApres("{U}{R}", {0, 1, 0, 2, 0, 0}, 0) == std::vector<int>{0, 0, 0, 1, 0, 0}, "un bleu et un rouge pris");
}

static void generiquePayeAvecLeReste() {
    verifier(reserveApres("{2}{G}", {0, 0, 0, 2, 1, 0}, 0) == std::vector<int>{0, 0, 0, 0, 0, 0}, "vert pour vert, rouge pour générique");
    verifier(reserveApres("{1}{G}", {0, 0, 0, 0, 2, 0}, 0) == std::vector<int>{0, 0, 0, 0, 0, 0}, "vert restant pour générique");
}

static void incolorePrisDAbord() {
    verifier(reserveApres("{2}", {0, 0, 0, 1, 0, 1}, 0) == std::vector<int>{0, 0, 0, 0, 0, 0}, "incolore puis rouge");
    verifier(reserveApres("{1}", {0, 0, 0, 1, 0, 1}, 0) == std::vector<int>{0, 0, 0, 1, 0, 0}, "incolore pris avant rouge");
}

static void plusAbondanteDAbord() {
    verifier(reserveApres("{1}", {1, 0, 0, 3, 1, 0}, 0) == std::vector<int>{1, 0, 0, 2, 1, 0}, "rouge, le plus abondant");
    verifier(reserveApres("{2}", {2, 0, 0, 0, 1, 0}, 0) == std::vector<int>{0, 0, 0, 0, 1, 0}, "un à un : blanc, puis égalité gagnée par blanc");
    verifier(reserveApres("{2}", {0, 0, 0, 2, 2, 0}, 0) == std::vector<int>{0, 0, 0, 1, 1, 0}, "un à un : rouge puis vert");
    verifier(reserveApres("{1}{G}", {2, 0, 0, 0, 2, 0}, 0) == std::vector<int>{1, 0, 0, 0, 1, 0}, "vert pour {G}, blanc garde un vert");
}

static void egaliteDansLOrdreDesCouleurs() {
    verifier(reserveApres("{1}", {0, 1, 0, 1, 1, 0}, 0) == std::vector<int>{0, 0, 0, 1, 1, 0}, "égalité : bleu avant rouge et vert");
    verifier(reserveApres("{1}", {1, 0, 1, 0, 0, 0}, 0) == std::vector<int>{0, 0, 1, 0, 0, 0}, "égalité : blanc avant noir");
}

static void paiementChoisi() {
    verifier(reserveApres("{1}{G}", {2, 0, 0, 0, 2, 0}, 0, {0, 0, 0, 0, 2, 0}) == std::vector<int>{2, 0, 0, 0, 0, 0},
             "générique payé en vert, comme choisi");
    verifier(reserveApres("{2}", {0, 0, 0, 1, 0, 3}, 0, {0, 0, 0, 1, 0, 1}) == std::vector<int>{0, 0, 0, 0, 0, 2},
             "rouge choisi malgré l'incolore");
    verifier(reserveApres("{X}{G}", {0, 0, 0, 2, 1, 0}, 2, {0, 0, 0, 2, 1, 0}) == std::vector<int>{0, 0, 0, 0, 0, 0}, "X payé comme choisi");
    verifier(reserveApres("", {1, 0, 0, 0, 0, 0}, 0, {0}) == std::vector<int>{1, 0, 0, 0, 0, 0}, "sort gratuit : rien dépensé");
}

static void verifierPaiementRefuse(const std::string& cout, const std::vector<int>& reserve, const std::vector<int>& paiement, int refus,
                                   const std::string& message) {
    int sort = 0;
    Partie partie(avecSort(cout, reserve, sort));
    Resultat resultat = partie.appliquer(0, LancerSort(sort, 0, 0, paiement));
    verifier(!resultat.accepte && resultat.refus == refus, message);
    verifier(partie.etat().joueurs[0].mana == reserve && partie.etat().objets[sort].zone == zone_main, message + " : rien ne bouge");
}

static void refusPaiementInvalide() {
    verifierPaiementRefuse("{1}{G}", {2, 0, 0, 0, 2, 0}, {2, 0, 0, 0, 0, 0}, refus_paiement_invalide, "refus : {G} payé en blanc");
    verifierPaiementRefuse("{1}{G}", {2, 0, 0, 0, 2, 0}, {0, 0, 0, 0, 1, 0}, refus_paiement_invalide, "refus : pas assez dépensé");
    verifierPaiementRefuse("{1}{G}", {2, 0, 0, 0, 2, 0}, {1, 0, 0, 0, 2, 0}, refus_paiement_invalide, "refus : trop dépensé");
    verifierPaiementRefuse("{1}", {2, 0, 0, 0, 0, 0}, {2, 0, 0, 0, 0, -1}, refus_paiement_invalide, "refus : dépense négative");
    verifierPaiementRefuse("{G}", {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 1}, refus_mana_insuffisant, "refus : mana choisi absent de la réserve");
}

static void coutX() {
    verifier(reserveApres("{X}{X}{G}", {0, 0, 0, 0, 5, 0}, 2) == std::vector<int>{0, 0, 0, 0, 0, 0}, "X = 2 : quatre génériques en plus");
    verifier(reserveApres("{X}{X}{G}", {0, 0, 0, 0, 1, 0}, 0) == std::vector<int>{0, 0, 0, 0, 0, 0}, "X = 0 : vert seul");
}

static void coutNul() {
    verifier(reserveApres("", {0, 0, 0, 0, 0, 0}, 0) == std::vector<int>{0, 0, 0, 0, 0, 0}, "sans coût : rien payé");
}

static void refusManaInsuffisant() {
    verifierManque("{1}{W}{W}", {1, 0, 0, 0, 0, 0}, 0, 2);
    verifierManque("{2}{G}", {0, 0, 0, 3, 0, 0}, 0, 1);
    verifierManque("{3}", {0, 0, 0, 0, 0, 1}, 0, 2);
    verifierManque("{X}{X}{G}", {0, 0, 0, 0, 3, 0}, 2, 2);
    verifierManque("{B}{B}", {0, 0, 0, 0, 0, 0}, 0, 2);
}

static void refusXInvalide() {
    int sort = 0;
    Partie sansX(avecSort("{1}", {0, 0, 0, 0, 0, 5}, sort));
    verifier(sansX.appliquer(0, LancerSort(sort, 2, 0)).refus == refus_x_invalide, "refus : X sur sort sans {X}");
    Partie negatif(avecSort("{X}{G}", {0, 0, 0, 0, 5, 0}, sort));
    verifier(negatif.appliquer(0, LancerSort(sort, -1, 0)).refus == refus_x_invalide, "refus : X négatif");
}

int main() {
    couleursPayees();
    generiquePayeAvecLeReste();
    incolorePrisDAbord();
    plusAbondanteDAbord();
    egaliteDansLOrdreDesCouleurs();
    paiementChoisi();
    refusPaiementInvalide();
    coutX();
    coutNul();
    refusManaInsuffisant();
    refusXInvalide();
    return 0;
}
