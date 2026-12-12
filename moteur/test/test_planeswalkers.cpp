#include "actions/ActiverCapacite.hpp"
#include "actions/DeclarerAttaquants.hpp"
#include "actions/DeclarerBloqueurs.hpp"
#include "actions/LancerSort.hpp"
#include "actions/PasserPriorite.hpp"
#include "cartes/CapaciteLoyaute.hpp"
#include "cartes/LectureCapacites.hpp"
#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "codes/Refus.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static int maitre = 0;
static int ours = 0;

// loyauté 3 ; « Testeur » : nom court du légendaire
static std::shared_ptr<const Carte> planeswalker() {
    Carte carte;
    carte.nom = "Testeur, Maître des tests";
    carte.types = {type_legendaire, type_planeswalker};
    carte.loyaute = 3;
    lireTexte(carte, "+1: You gain 2 life.\n\xe2\x88\x92" "2: Testeur deals 3 damage to target creature.\n\xe2\x88\x92" "4: Draw two cards.");
    verifier(carte.lignesNonLues.empty() && carte.capacites.size() == 3, "trois capacités de loyauté lues");
    return std::make_shared<const Carte>(carte);
}

static void resoudre(Partie& partie) {
    partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
    partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
}

// lancé et résolu : en jeu avec sa loyauté (306.5b)
static Partie enJeu() {
    Etat etat = etatDeDepart();
    etat.tour = 3;
    etat.etape = etape_principale_1;
    maitre = ajouterObjet(etat, planeswalker(), 0, zone_main);
    ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(maitre, 0, 0)).accepte, "lancé");
    resoudre(partie);
    verifier(partie.etat().objets[maitre].zone == zone_champ_de_bataille && partie.etat().objets[maitre].loyaute == 3, "arrive avec 3 loyauté");
    return partie;
}

static void lecture() {
    std::shared_ptr<const CapaciteLoyaute> moins = lireCapaciteLoyaute("\xe2\x88\x92" "1: You gain 2 life.", "Dovin Baan", 0);
    verifier(moins != nullptr && moins->cout() == -1, "−1 lu");
    verifier(lireCapaciteLoyaute("{2}: Draw a card.", "X", 0) == nullptr, "pas une capacité de loyauté");
}

// 606.4 : loyauté payée tout de suite ; une seule par tour
static void activer() {
    Partie partie = enJeu();
    verifier(partie.appliquer(0, ActiverCapacite(maitre, 0)).accepte && partie.etat().objets[maitre].loyaute == 4, "+1 : loyauté 4");
    resoudre(partie);
    verifier(partie.etat().joueurs[0].vie == 22, "2 PV");
    verifier(partie.essayer(0, ActiverCapacite(maitre, 2)).refus == refus_loyaute_deja_activee, "refus : déjà activée ce tour");
}

static void refus() {
    Partie partie = enJeu();
    Resultat cher = partie.essayer(0, ActiverCapacite(maitre, 2));
    verifier(cher.refus == refus_loyaute_insuffisante && cher.valeurDuRefus == 1, "refus : il manque 1 loyauté");
    Etat fin = partie.etat();
    fin.etape = etape_fin;
    verifier(Partie(fin).essayer(0, ActiverCapacite(maitre, 0)).refus == refus_sort_hors_phase, "refus : pas au moment d'un rituel");
}

// −2 avec 3 : 1 restant ; 120.3c : dégâts retirent la loyauté ; 704.5i : 0, cimetière
static void degatsEtEpuisement() {
    Partie partie = enJeu();
    verifier(partie.appliquer(0, ActiverCapacite(maitre, 1, 0, {Cible{false, ours}})).accepte, "−2 sur l'ours");
    resoudre(partie);
    verifier(partie.etat().objets[ours].zone == zone_cimetiere && partie.etat().objets[maitre].loyaute == 1, "ours détruit, loyauté 1");

    Etat etat = partie.etat();
    int choc = ajouterObjet(etat, fabriquerSort(type_ephemere, "", "This deals 2 damage to any target."), 1, zone_main);
    etat.joueurAttendu = 1;
    Partie bob(etat);
    bob.appliquer(1, LancerSort(choc, 0, 0, {}, {Cible{false, maitre}}));
    resoudre(bob);
    verifier(bob.etat().objets[maitre].zone == zone_cimetiere, "plus de loyauté : cimetière");
}

// 508.1b : Bob attaque le planeswalker, pas Alice
static void attaquer() {
    Partie partie = enJeu();
    Etat etat = partie.etat();
    etat.joueurActif = 1;
    etat.joueurAttendu = 1;
    etat.tour = 4;
    etat.etape = etape_attaquants;
    etat.decisionAttendue = decision_attaquants;
    int oursDAlice = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    Partie combat(etat);
    verifier(combat.essayer(1, DeclarerAttaquants({}, {Lien{ours, oursDAlice}})).refus == refus_attaque_cible_invalide, "refus : pas un planeswalker");
    verifier(combat.appliquer(1, DeclarerAttaquants({}, {Lien{ours, maitre}})).accepte, "attaque le planeswalker");
    verifier(combat.etat().combat.size() == 1 && combat.etat().combat[0].planeswalker == maitre, "planeswalker attaqué");
    for (int i = 0; i < 12 && combat.etat().etape != etape_fin_combat; i++) {
        if (combat.etat().decisionAttendue == decision_bloqueurs) combat.appliquer(0, DeclarerBloqueurs({}));
        else combat.appliquer(combat.etat().joueurAttendu, PasserPriorite());
    }
    verifier(combat.etat().objets[maitre].loyaute == 1 && combat.etat().joueurs[0].vie == 20, "2 loyauté perdue, Alice intacte");
}

int main() {
    lecture();
    activer();
    refus();
    degatsEtEpuisement();
    attaquer();
    return 0;
}
