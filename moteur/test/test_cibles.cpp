#include "actions/LancerSort.hpp"
#include "actions/PasserPriorite.hpp"
#include "codes/Evenements.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static Resultat lancer(Etat etat, int sort, std::vector<Cible> cibles) {
    Partie partie(etat);
    return partie.appliquer(0, LancerSort(sort, 0, 0, {}, cibles));
}

static int sortEn(Etat& etat, const std::string& texte) {
    return ajouterObjet(etat, fabriquerSort(type_ephemere, "", texte), 0, zone_main);
}

static void verifierRefus(Etat etat, int sort, std::vector<Cible> cibles, int refus, const std::string& message) {
    Resultat resultat = lancer(etat, sort, cibles);
    verifier(!resultat.accepte && resultat.refus == refus, message);
}

static void cibleGardeeSurLaPile() {
    Etat etat = etatDeDepart();
    int sort = sortEn(etat, "This deals 4 damage to any target.");
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(sort, 0, 0, {}, {Cible{true, 1}})).accepte, "any target : un joueur");
    verifier(partie.etat().pile.size() == 1 && partie.etat().pile[0].cibles.size() == 1 && partie.etat().pile[0].cibles[0].joueur
                 && partie.etat().pile[0].cibles[0].id == 1,
             "cible gardée sur l'élément");
}

static void nombreDeCibles() {
    Etat etat = etatDeDepart();
    int sort = sortEn(etat, "This deals 4 damage to any target.");
    verifierRefus(etat, sort, {}, refus_nombre_de_cibles, "refus : cible manquante");
    verifierRefus(etat, sort, {Cible{true, 1}, Cible{true, 0}}, refus_nombre_de_cibles, "refus : cible en trop");
    int pioche = sortEn(etat, "Draw a card.");
    verifierRefus(etat, pioche, {Cible{true, 1}}, refus_nombre_de_cibles, "refus : cible pour un sort qui n'en a pas");
}

static void refusParMotif() {
    Etat etat = etatDeDepart();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    int enMain = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_main);
    int miens = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    int talisman = ajouterObjet(etat, fabriquerCreature(2, 2, {mot_cle_defense_talismanique}), 1, zone_champ_de_bataille);
    int mienTalisman = ajouterObjet(etat, fabriquerCreature(2, 2, {mot_cle_defense_talismanique}), 0, zone_champ_de_bataille);

    verifierRefus(etat, sortEn(etat, "Destroy target artifact or enchantment."), {Cible{false, ours}}, refus_cible_type, "refus : mauvais type");
    int kujar = sortEn(etat, "Put a +1/+1 counter on target creature you control.");
    verifierRefus(etat, kujar, {Cible{false, ours}}, refus_cible_controleur, "refus : créature adverse");
    verifier(lancer(etat, kujar, {Cible{false, miens}}).accepte, "créature à soi acceptée");
    int detruire = sortEn(etat, "Destroy target creature.");
    verifierRefus(etat, detruire, {Cible{false, enMain}}, refus_cible_invalide, "refus : pas en jeu");
    verifierRefus(etat, detruire, {Cible{true, 1}}, refus_cible_pas_un_joueur, "refus : un joueur");
    verifierRefus(etat, detruire, {Cible{false, talisman}}, refus_cible_defense_talismanique, "refus : défense talismanique adverse");
    verifier(lancer(etat, detruire, {Cible{false, mienTalisman}}).accepte, "défense talismanique : soi-même peut cibler");
    verifierRefus(etat, sortEn(etat, "Destroy target creature with power 3 or greater."), {Cible{false, ours}}, refus_cible_force, "refus : force");
    verifierRefus(etat, sortEn(etat, "This deals 3 damage to target attacking or blocking creature."), {Cible{false, ours}},
                  refus_cible_pas_attaquante, "refus : ni attaquante ni bloqueuse");
    verifierRefus(etat, sortEn(etat, "Return target tapped creature to its owner's hand."), {Cible{false, ours}}, refus_cible_pas_engagee,
                  "refus : pas engagée");
    verifierRefus(etat, sortEn(etat, "This deals 4 damage to target creature with flying."), {Cible{false, ours}}, refus_cible_sans_mot_cle,
                  "refus : sans le vol");
    verifierRefus(etat, sortEn(etat, "Target opponent discards two cards."), {Cible{true, 0}}, refus_cible_controleur, "refus : soi n'est pas un adversaire");
}

static void valeurDeMana() {
    Etat etat = etatDeDepart();
    int petit = ajouterObjet(etat, fabriquerCarte({type_artefact}, "{2}{W}"), 1, zone_champ_de_bataille);
    int gros = ajouterObjet(etat, fabriquerCarte({type_artefact}, "{5}"), 1, zone_champ_de_bataille);
    int fragmentize = sortEn(etat, "Destroy target artifact or enchantment with mana value 4 or less.");
    verifier(lancer(etat, fragmentize, {Cible{false, petit}}).accepte, "valeur 3 acceptée");
    verifierRefus(etat, fragmentize, {Cible{false, gros}}, refus_cible_valeur, "refus : valeur 5");
}

static void ciblesPossibles() {
    Etat etat = etatDeDepart();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    ajouterObjet(etat, fabriquerTerrain(), 1, zone_champ_de_bataille);
    int miens = ajouterObjet(etat, fabriquerCreature(1, 1, {}), 0, zone_champ_de_bataille);
    int sort = sortEn(etat, "This deals 4 damage to any target.");
    Partie partie(etat);
    std::vector<std::vector<Cible>> possibles = partie.ciblesPossibles(0, sort);
    verifier(possibles.size() == 1 && possibles[0].size() == 4, "deux joueurs et deux créatures, pas le terrain");
    int kujar = sortEn(etat, "Put a +1/+1 counter on target creature you control.");
    Partie autre(etat);
    std::vector<std::vector<Cible>> miennes = autre.ciblesPossibles(0, kujar);
    verifier(miennes.size() == 1 && miennes[0].size() == 1 && miennes[0][0].id == miens && !miennes[0][0].joueur, "seulement ma créature");
    verifier(autre.ciblesPossibles(0, sortEn(etat, "Draw a card.")).empty(), "sans cible : aucun rang");
    verifier(ours >= 0, "créature adverse posée");
}

// 608.2b
static void cibleDisparueSansEffet() {
    Etat etat = etatDeDepart();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    int sort = sortEn(etat, "Destroy target creature.");
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(sort, 0, 0, {}, {Cible{false, ours}})).accepte, "sort lancé");
    Etat suite = partie.etat();
    suite.objets[ours].zone = zone_cimetiere;
    Partie apres(suite);
    apres.appliquer(0, PasserPriorite());
    apres.appliquer(1, PasserPriorite());
    verifier(apres.etat().pile.empty() && apres.etat().objets[sort].zone == zone_cimetiere, "sort au cimetière");
    bool sansEffet = false;
    for (const Evenement& evenement : apres.journal().evenements) {
        sansEffet = sansEffet || (evenement.code == evenement_sans_effet && evenement.a == sort);
    }
    verifier(sansEffet, "événement sans effet");
}

int main() {
    cibleGardeeSurLaPile();
    nombreDeCibles();
    refusParMotif();
    valeurDeMana();
    ciblesPossibles();
    cibleDisparueSansEffet();
    return 0;
}
