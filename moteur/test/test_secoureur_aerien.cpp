// exemple complet de docs/modele_chr.md §8
#include "actions/DeclarerAttaquants.hpp"
#include "actions/DeclarerBloqueurs.hpp"
#include "actions/PasserPriorite.hpp"
#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "codes/Evenements.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Refus.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static int secoureur = 0;
static int ours = 1;
static int araignee = 2;

// tour 5 d'Alice, étape des attaquants
static Etat situation() {
    Etat etat = etatDeDepart();
    etat.tour = 5;
    etat.etape = etape_attaquants;
    etat.decisionAttendue = decision_attaquants;
    secoureur = ajouterObjet(etat, fabriquerCreature(2, 3, {mot_cle_vol, mot_cle_vigilance, mot_cle_lien_de_vie}), 0, zone_champ_de_bataille);
    etat.objets[secoureur].arriveAuTour = 4;
    ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    etat.objets[ours].arriveAuTour = 2;
    araignee = ajouterObjet(etat, fabriquerCreature(1, 4, {mot_cle_portee}), 1, zone_champ_de_bataille);
    etat.objets[araignee].arriveAuTour = 3;
    return etat;
}

static void passerDeuxFois(Partie& partie) {
    partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
    partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
}

// Alice attaque Bob, puis on arrive aux bloqueurs
static Partie attaqueDeBob() {
    Partie partie(situation());
    verifier(partie.appliquer(0, DeclarerAttaquants({Lien{secoureur, 1}})).accepte, "Secoureur attaque Bob");
    verifier(!partie.etat().objets[secoureur].engage, "vigilance : Secoureur reste dégagé");
    passerDeuxFois(partie);
    verifier(partie.etat().etape == etape_bloqueurs && partie.etat().decisionAttendue == decision_bloqueurs, "Bob doit bloquer");
    return partie;
}

static void oursNeBloquePas() {
    Partie partie = attaqueDeBob();
    Resultat resultat = partie.appliquer(1, DeclarerBloqueurs({Lien{ours, secoureur}}));
    verifier(!resultat.accepte && resultat.refus == refus_bloqueur_vol, "refus : l'ours ne bloque pas un volant");
}

static void araigneeBloque() {
    Partie partie = attaqueDeBob();
    verifier(partie.appliquer(1, DeclarerBloqueurs({Lien{araignee, secoureur}})).accepte, "portée : l'araignée bloque");
    passerDeuxFois(partie);
    verifier(partie.etat().etape == etape_degats, "étape des dégâts");
    verifier(partie.etat().objets[araignee].degatsMarques == 2 && partie.etat().objets[secoureur].degatsMarques == 1, "dégâts échangés");
    verifier(partie.etat().joueurs[1].vie == 20 && partie.etat().joueurs[0].vie == 22, "lien de vie sur l'araignée : Alice à 22");
}

static void sansBlocage() {
    Partie partie = attaqueDeBob();
    verifier(partie.appliquer(1, DeclarerBloqueurs({})).accepte, "Bob ne bloque pas");
    int avant = partie.journal().evenements.size();
    passerDeuxFois(partie);
    verifier(partie.etat().joueurs[1].vie == 18, "Bob à 18");
    verifier(partie.etat().joueurs[0].vie == 22, "Alice à 22");
    const std::vector<Evenement>& evenements = partie.journal().evenements;
    int degats = -1;
    int gain = -1;
    for (int numero = avant; numero < evenements.size(); numero++) {
        if (evenements[numero].code == evenement_degats_joueur) {
            degats = numero;
        }
        if (evenements[numero].code == evenement_lien_de_vie) {
            gain = numero;
        }
    }
    verifier(degats >= 0 && evenements[degats].a == secoureur && evenements[degats].b == 1 && evenements[degats].c == 2, "dégâts notés");
    verifier(evenements[evenements[degats].cause].code == evenement_etape, "dégâts causés par l'étape des dégâts");
    verifier(gain >= 0 && evenements[gain].cause == degats && evenements[gain].b == 0 && evenements[gain].c == 2, "gain causé par les dégâts");
}

int main() {
    oursNeBloquePas();
    araigneeBloque();
    sansBlocage();
    return 0;
}
