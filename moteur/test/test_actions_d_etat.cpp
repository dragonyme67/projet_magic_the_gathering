#include "actions/Abandonner.hpp"
#include "actions/JouerTerrain.hpp"
#include "actions/PasserPriorite.hpp"
#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "codes/Evenements.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Refus.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

// etatDeDepart : tour 1, joueur 0 actif, phase principale 1, priorité au joueur 0 ; une passe donne priorité à Bob

static bool aEvenement(const Partie& partie, int code, int a) {
    for (const Evenement& evenement : partie.journal().evenements) {
        if (evenement.code == code && evenement.a == a) {
            return true;
        }
    }
    return false;
}

static void zeroPointDeViePerd() {
    Etat etat = etatDeDepart();
    etat.joueurs[1].vie = 0;
    Partie partie(etat);
    verifier(partie.appliquer(0, PasserPriorite()).accepte, "passe acceptée");
    const Etat& apres = partie.etat();
    verifier(apres.joueurs[1].aPerdu && !apres.joueurs[0].aPerdu, "Bob a perdu");
    verifier(apres.partieTerminee && apres.vainqueur == 0, "partie terminée, Alice gagne");
    verifier(aEvenement(partie, evenement_defaite, 1) && aEvenement(partie, evenement_victoire, 0), "défaite et victoire notées");
}

static void viesNegativesPerdent() {
    Etat etat = etatDeDepart();
    etat.joueurs[0].vie = -3;
    Partie partie(etat);
    partie.appliquer(0, PasserPriorite());
    verifier(partie.etat().joueurs[0].aPerdu && partie.etat().vainqueur == 1, "vie négative : Alice perd");
}

static void piocheDansLeVidePerd() {
    Etat etat = etatDeDepart();
    etat.tour = 2;
    etat.joueurActif = 1;
    etat.joueurAttendu = 1;
    etat.etape = etape_entretien;
    Partie partie(etat);
    partie.appliquer(1, PasserPriorite());
    partie.appliquer(0, PasserPriorite());
    verifier(partie.etat().etape == etape_pioche, "étape de pioche");
    verifier(partie.etat().joueurs[1].aPerdu && partie.etat().vainqueur == 0, "pioche dans le vide : Bob perd avant d'avoir priorité");
}

static void deuxDefaitesPartieNulle() {
    Etat etat = etatDeDepart();
    etat.joueurs[0].vie = 0;
    etat.joueurs[1].vie = 0;
    Partie partie(etat);
    partie.appliquer(0, PasserPriorite());
    verifier(partie.etat().partieTerminee && partie.etat().vainqueur == -1, "deux défaites : partie nulle");
    bool nulle = false;
    for (const Evenement& evenement : partie.journal().evenements) {
        nulle = nulle || evenement.code == evenement_partie_nulle;
    }
    verifier(nulle, "partie nulle notée");
}

static void creatureMortePourDegats() {
    Etat etat = etatDeDepart();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    int blesse = ajouterObjet(etat, fabriquerCreature(3, 3, {}), 0, zone_champ_de_bataille);
    etat.objets[ours].degatsMarques = 2;
    etat.objets[blesse].degatsMarques = 2;
    Partie partie(etat);
    partie.appliquer(0, PasserPriorite());
    verifier(partie.etat().objets[ours].zone == zone_cimetiere && partie.etat().objets[ours].degatsMarques == 0, "dégâts mortels : au cimetière, neuf");
    verifier(partie.etat().objets[blesse].zone == zone_champ_de_bataille, "dégâts non mortels : reste en jeu");
    verifier(aEvenement(partie, evenement_meurt, ours), "mort notée");
    verifier(!partie.etat().partieTerminee, "partie continue");
}

static void contactMortelTue() {
    Etat etat = etatDeDepart();
    int geant = ajouterObjet(etat, fabriquerCreature(6, 6, {}), 0, zone_champ_de_bataille);
    etat.objets[geant].degatsMarques = 1;
    etat.objets[geant].blesseParContactMortel = true;
    Partie partie(etat);
    partie.appliquer(0, PasserPriorite());
    verifier(partie.etat().objets[geant].zone == zone_cimetiere && !partie.etat().objets[geant].blesseParContactMortel, "contact mortel : mort");
}

static void enduranceNulleMeurt() {
    Etat etat = etatDeDepart();
    int ombre = ajouterObjet(etat, fabriquerCreature(1, 0, {}), 0, zone_champ_de_bataille);
    int terrain = ajouterObjet(etat, fabriquerTerrain(), 0, zone_champ_de_bataille);
    int affaibli = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    etat.objets[affaibli].compteurs = {Compteur{-1, -1, 3}};
    Partie partie(etat);
    partie.appliquer(0, PasserPriorite());
    verifier(partie.etat().objets[ombre].zone == zone_cimetiere, "endurance 0 : mort");
    verifier(partie.etat().objets[affaibli].zone == zone_cimetiere, "endurance négative par compteurs : mort");
    verifier(partie.etat().objets[terrain].zone == zone_champ_de_bataille, "terrain 0/0 : pas une créature, reste");
}

static void mortsAvantPrioriteApresLesDegats() {
    Etat etat = etatDeDepart();
    etat.tour = 3;
    etat.etape = etape_bloqueurs;
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    int loup = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    etat.combat = {Attaque{ours, 1, {loup}}};
    Partie partie(etat);
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().etape == etape_degats && partie.etat().decisionAttendue == decision_priorite, "priorité dans l'étape des dégâts");
    verifier(partie.etat().objets[ours].zone == zone_cimetiere && partie.etat().objets[loup].zone == zone_cimetiere,
             "les deux ours meurent avant la priorité");
    verifier(partie.etat().combat.empty(), "morts retirés du combat");
}

static void abandon() {
    Partie partie(etatDeDepart());
    Resultat resultat = partie.appliquer(1, Abandonner());
    verifier(resultat.accepte, "abandon sans priorité accepté");
    verifier(partie.etat().joueurs[1].aPerdu && partie.etat().partieTerminee && partie.etat().vainqueur == 0, "Bob abandonne, Alice gagne");
}

static void partieTermineeRefuseTout() {
    Etat etat = etatDeDepart();
    etat.partieTerminee = true;
    etat.vainqueur = 0;
    etat.joueurs[1].aPerdu = true;
    int terrain = ajouterObjet(etat, fabriquerTerrain(), 0, zone_main);
    Partie partie(etat);
    Resultat passe = partie.appliquer(0, PasserPriorite());
    verifier(!passe.accepte && passe.refus == refus_partie_terminee, "refus : passer après la fin");
    Resultat joue = partie.appliquer(0, JouerTerrain(terrain));
    verifier(!joue.accepte && joue.refus == refus_partie_terminee, "refus : jouer un terrain après la fin");
    Resultat abandonne = partie.appliquer(0, Abandonner());
    verifier(!abandonne.accepte && abandonne.refus == refus_partie_terminee, "refus : abandonner après la fin");
    verifier(partie.etat().objets[terrain].zone == zone_main, "rien ne bouge");
}

int main() {
    zeroPointDeViePerd();
    viesNegativesPerdent();
    piocheDansLeVidePerd();
    deuxDefaitesPartieNulle();
    creatureMortePourDegats();
    contactMortelTue();
    enduranceNulleMeurt();
    mortsAvantPrioriteApresLesDegats();
    abandon();
    partieTermineeRefuseTout();
    return 0;
}
