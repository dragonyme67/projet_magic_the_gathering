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

// tour 3 d'Alice (0) : ours et volant attaquent Bob (1), étape des bloqueurs, Bob doit déclarer
static int ours = 0;
static int volant = 1;
static int menace = 2;
static int oursDeBob = 3;
static int araignee = 4;
static int oiseau = 5;
static int loup = 6;
static int restee = 7;

static Etat aBloquer() {
    Etat etat = etatDeDepart();
    etat.tour = 3;
    etat.etape = etape_bloqueurs;
    etat.joueurAttendu = 1;
    etat.decisionAttendue = decision_bloqueurs;
    ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    volant = ajouterObjet(etat, fabriquerCreature(2, 3, {mot_cle_vol}), 0, zone_champ_de_bataille);
    menace = ajouterObjet(etat, fabriquerCreature(3, 3, {mot_cle_menace}), 0, zone_champ_de_bataille);
    oursDeBob = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    araignee = ajouterObjet(etat, fabriquerCreature(1, 4, {mot_cle_portee}), 1, zone_champ_de_bataille);
    oiseau = ajouterObjet(etat, fabriquerCreature(1, 1, {mot_cle_vol}), 1, zone_champ_de_bataille);
    loup = ajouterObjet(etat, fabriquerCreature(3, 1, {}), 1, zone_champ_de_bataille);
    restee = ajouterObjet(etat, fabriquerCreature(1, 1, {}), 0, zone_champ_de_bataille);
    etat.combat = {Attaque{ours, 1}, Attaque{volant, 1}, Attaque{menace, 1}};
    return etat;
}

static void verifierBlocage(const std::vector<Lien>& liens, const std::string& message) {
    Partie partie(aBloquer());
    verifier(partie.appliquer(1, DeclarerBloqueurs(liens)).accepte, message);
}

static void verifierRefus(const Etat& etat, int joueur, const std::vector<Lien>& liens, int refus, const std::string& message) {
    Partie partie(etat);
    Resultat resultat = partie.appliquer(joueur, DeclarerBloqueurs(liens));
    verifier(!resultat.accepte && resultat.refus == refus, message);
    verifier(partie.etat().decisionAttendue == etat.decisionAttendue, message + " : décision toujours attendue");
    for (const Attaque& attaque : partie.etat().combat) {
        verifier(attaque.bloqueurs.empty(), message + " : aucun bloqueur");
    }
}

static const Attaque& attaqueDe(const Etat& etat, int attaquant) {
    for (const Attaque& attaque : etat.combat) {
        if (attaque.attaquant == attaquant) {
            return attaque;
        }
    }
    verifier(false, "attaquant introuvable");
    return etat.combat[0];
}

static void etapeDesBloqueursDemandeUneDeclaration() {
    Etat etat = etatDeDepart();
    etat.tour = 3;
    etat.etape = etape_attaquants;
    etat.decisionAttendue = decision_attaquants;
    int attaquant = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    Partie partie(etat);
    partie.appliquer(0, DeclarerAttaquants({Lien{attaquant, 1}}));
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().etape == etape_bloqueurs, "étape des bloqueurs");
    verifier(partie.etat().joueurAttendu == 1 && partie.etat().decisionAttendue == decision_bloqueurs, "Bob doit déclarer");
}

static void blocageAccepte() {
    Partie partie(aBloquer());
    Resultat resultat = partie.appliquer(1, DeclarerBloqueurs({Lien{oursDeBob, ours}}));
    verifier(resultat.accepte, "blocage accepté");
    verifier(attaqueDe(partie.etat(), ours).bloqueurs == std::vector<int>{oursDeBob}, "ours de Bob bloque ours");
    verifier(attaqueDe(partie.etat(), volant).bloqueurs.empty(), "volant pas bloqué");
    verifier(partie.etat().joueurAttendu == 0 && partie.etat().decisionAttendue == decision_priorite, "priorité au joueur actif");
    const Evenement& evenement = partie.journal().evenements.back();
    verifier(evenement.code == evenement_blocage && evenement.a == oursDeBob && evenement.b == ours, "blocage noté");
}

static void sansBloqueur() {
    verifierBlocage({}, "aucun bloqueur");
}

static void volBloqueParVolOuPortee() {
    verifierBlocage({Lien{araignee, volant}}, "portée bloque volant");
    verifierBlocage({Lien{oiseau, volant}}, "vol bloque volant");
    verifierBlocage({Lien{oiseau, ours}}, "volant bloque créature au sol");
}

static void plusieursBloqueursSurUnAttaquant() {
    Partie partie(aBloquer());
    verifier(partie.appliquer(1, DeclarerBloqueurs({Lien{oursDeBob, menace}, Lien{loup, menace}})).accepte, "menace bloquée par deux");
    verifier(attaqueDe(partie.etat(), menace).bloqueurs.size() == 2, "deux bloqueurs notés");
}

static void bloqueurMortGardeLAttaquantBloque() {
    Etat etat = aBloquer();
    etat.combat[0].bloqueurs = {oursDeBob};
    etat.objets[oursDeBob].zone = zone_cimetiere;
    verifier(attaqueDe(projeterPuisRelire(etat).etat(), ours).bloqueurs == std::vector<int>{oursDeBob}, "bloqueur hors jeu : attaquant reste bloqué");
}

static void refusPasTaDecision() {
    verifierRefus(aBloquer(), 0, {Lien{restee, ours}}, refus_pas_ta_decision, "refus : Alice ne bloque pas");
    verifierRefus(aBloquer(), 0, {}, refus_pas_ta_decision, "refus : déclaration vide d'Alice");
}

static void refusDejaDeclare() {
    verifierRefus(aBloquer(), 1, {Lien{loup, ours}, Lien{loup, menace}}, refus_bloqueur_deja_declare, "refus : bloqueur sur deux attaquants");
}

static void refusPasUnAttaquant() {
    verifierRefus(aBloquer(), 1, {Lien{oursDeBob, restee}}, refus_bloque_pas_un_attaquant, "refus : créature qui n'attaque pas");
}

static void refusBloqueurInvalide() {
    verifierRefus(aBloquer(), 1, {Lien{restee, ours}}, refus_bloqueur_invalide, "refus : créature d'Alice");
    Etat etat = aBloquer();
    int enMain = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_main);
    int terrain = ajouterObjet(etat, fabriquerTerrain(), 1, zone_champ_de_bataille);
    verifierRefus(etat, 1, {Lien{enMain, ours}}, refus_bloqueur_invalide, "refus : créature en main");
    verifierRefus(etat, 1, {Lien{terrain, ours}}, refus_bloqueur_invalide, "refus : terrain");
}

static void refusBloqueurEngage() {
    Etat etat = aBloquer();
    etat.objets[oursDeBob].engage = true;
    verifierRefus(etat, 1, {Lien{oursDeBob, ours}}, refus_bloqueur_engage, "refus : bloqueur engagé");
}

static void refusVol() {
    verifierRefus(aBloquer(), 1, {Lien{oursDeBob, volant}}, refus_bloqueur_vol, "refus : ours ne bloque pas volant");
}

static void refusMenace() {
    verifierRefus(aBloquer(), 1, {Lien{loup, menace}}, refus_bloqueur_menace, "refus : menace bloquée par un seul");
}

int main() {
    etapeDesBloqueursDemandeUneDeclaration();
    blocageAccepte();
    sansBloqueur();
    volBloqueParVolOuPortee();
    plusieursBloqueursSurUnAttaquant();
    bloqueurMortGardeLAttaquantBloque();
    refusPasTaDecision();
    refusDejaDeclare();
    refusPasUnAttaquant();
    refusBloqueurInvalide();
    refusBloqueurEngage();
    refusVol();
    refusMenace();
    return 0;
}
