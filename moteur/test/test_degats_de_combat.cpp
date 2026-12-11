#include "actions/PasserPriorite.hpp"
#include "actions/RepartirDegats.hpp"
#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "codes/Evenements.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Refus.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

// tour 3 d'Alice (0), fin de l'étape des bloqueurs, priorité à Alice ; deux passes mènent aux dégâts
static Etat finDesBloqueurs() {
    Etat etat = etatDeDepart();
    etat.tour = 3;
    etat.etape = etape_bloqueurs;
    return etat;
}

static int creature(Etat& etat, int joueur, int force, int endurance, const std::vector<int>& motsCles) {
    return ajouterObjet(etat, fabriquerCreature(force, endurance, motsCles), joueur, zone_champ_de_bataille);
}

// somme des dégâts reçus au journal : comptés même si la créature est morte depuis
static int degatsRecus(const Partie& partie, int objet) {
    int total = 0;
    for (const Evenement& evenement : partie.journal().evenements) {
        if (evenement.code == evenement_degats_objet && evenement.b == objet) {
            total += evenement.c;
        }
    }
    return total;
}

static Partie jusquA(const Etat& etat, int etape) {
    Partie partie(etat);
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().etape == etape, "étape atteinte");
    return partie;
}

static Partie jusquAuxDegats(const Etat& etat) {
    return jusquA(etat, etape_degats);
}

// ours 4/4 d'Alice bloqué par deux 2/2 de Bob
static int attaquant = 0;
static int premier = 1;
static int second = 2;

static Etat deuxBloqueurs(const std::vector<int>& motsCles) {
    Etat etat = finDesBloqueurs();
    attaquant = creature(etat, 0, 4, 4, motsCles);
    premier = creature(etat, 1, 2, 2, {});
    second = creature(etat, 1, 2, 2, {});
    etat.combat = {Attaque{attaquant, 1, {premier, second}}};
    return etat;
}

static void verifierRefus(const Etat& etat, int joueur, const std::map<int, int>& parts, int refus, const std::string& message) {
    Partie partie = jusquAuxDegats(etat);
    Resultat resultat = partie.appliquer(joueur, RepartirDegats(attaquant, parts));
    verifier(!resultat.accepte && resultat.refus == refus, message);
    verifier(partie.etat().decisionAttendue == decision_repartition && degatsRecus(partie, premier) == 0,
             message + " : rien n'est infligé");
}

static void nonBloqueFrappeLeJoueur() {
    Etat etat = finDesBloqueurs();
    int ours = creature(etat, 0, 3, 3, {});
    etat.combat = {Attaque{ours, 1}};
    Partie partie = jusquAuxDegats(etat);
    verifier(partie.etat().joueurs[1].vie == 17, "Bob perd 3");
    verifier(partie.etat().joueurAttendu == 0 && partie.etat().decisionAttendue == decision_priorite, "priorité à Alice après dégâts");
}

static void bloqueEchangeDesDegats() {
    Etat etat = finDesBloqueurs();
    int ours = creature(etat, 0, 3, 3, {});
    int mur = creature(etat, 1, 1, 4, {});
    etat.combat = {Attaque{ours, 1, {mur}}};
    Partie partie = jusquAuxDegats(etat);
    verifier(partie.etat().joueurs[1].vie == 20, "attaquant bloqué : Bob ne perd rien");
    verifier(degatsRecus(partie, mur) == 3, "bloqueur reçoit 3");
    verifier(degatsRecus(partie, ours) == 1, "attaquant reçoit 1");
}

static void bloqueurPartiAucunDegat() {
    Etat etat = finDesBloqueurs();
    int ours = creature(etat, 0, 3, 3, {});
    int mur = ajouterObjet(etat, fabriquerCreature(1, 4, {}), 1, zone_cimetiere);
    etat.combat = {Attaque{ours, 1, {mur}}};
    Partie partie = jusquAuxDegats(etat);
    verifier(partie.etat().joueurs[1].vie == 20, "bloqueur parti : attaquant reste bloqué");
    verifier(degatsRecus(partie, ours) == 0, "aucun dégât à l'attaquant");
}

static void forceNulleNInfligeRien() {
    Etat etat = finDesBloqueurs();
    int mur = creature(etat, 0, 0, 4, {});
    etat.combat = {Attaque{mur, 1}};
    verifier(jusquAuxDegats(etat).etat().joueurs[1].vie == 20, "force 0 : aucun dégât");
}

static void degatsEffacesAuNettoyage() {
    Etat etat = etatDeDepart();
    etat.etape = etape_fin;
    int ours = creature(etat, 0, 3, 3, {});
    etat.objets[ours].degatsMarques = 2;
    Partie partie(etat);
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().tour == 2, "tour suivant");
    verifier(partie.etat().objets[ours].zone == zone_champ_de_bataille, "créature blessée toujours en jeu");
    verifier(partie.etat().objets[ours].degatsMarques == 0, "dégâts effacés");
}

static void plusieursBloqueursAttendentLaRepartition() {
    Partie partie = jusquAuxDegats(deuxBloqueurs({}));
    verifier(partie.etat().joueurAttendu == 0 && partie.etat().decisionAttendue == decision_repartition, "Alice doit répartir");
    verifier(degatsRecus(partie, premier) == 0 && degatsRecus(partie, attaquant) == 0, "aucun dégât avant");
    Resultat resultat = partie.appliquer(0, RepartirDegats(attaquant, {{premier, 3}, {second, 1}}));
    verifier(resultat.accepte, "répartition acceptée");
    verifier(degatsRecus(partie, premier) == 3 && degatsRecus(partie, second) == 1, "dégâts répartis");
    verifier(degatsRecus(partie, attaquant) == 4, "les deux bloqueurs frappent l'attaquant");
    verifier(partie.etat().objets[premier].zone == zone_cimetiere && partie.etat().objets[attaquant].zone == zone_cimetiere,
             "dégâts mortels : premier bloqueur et attaquant morts");
    verifier(partie.etat().objets[second].zone == zone_champ_de_bataille && partie.etat().objets[second].degatsMarques == 1,
             "second bloqueur survit, dégâts marqués");
    verifier(partie.etat().joueurs[1].vie == 20, "Bob ne perd rien");
    verifier(partie.etat().decisionAttendue == decision_priorite && partie.etat().joueurAttendu == 0, "priorité à Alice");
    verifier(partie.etat().combat[0].repartition.empty(), "répartition effacée après les dégâts");
}

static void toutSurUnSeulBloqueur() {
    Partie partie = jusquAuxDegats(deuxBloqueurs({}));
    verifier(partie.appliquer(0, RepartirDegats(attaquant, {{premier, 4}})).accepte, "tout sur le premier");
    verifier(degatsRecus(partie, premier) == 4 && degatsRecus(partie, second) == 0, "second épargné");
}

static void pietinementAvecRepartition() {
    Partie partie = jusquAuxDegats(deuxBloqueurs({mot_cle_pietinement}));
    verifier(partie.appliquer(0, RepartirDegats(attaquant, {{premier, 2}, {second, 2}})).accepte, "piétinement : force entière aux bloqueurs");
    Partie surplus = jusquAuxDegats(deuxBloqueurs({mot_cle_pietinement}));
    surplus.appliquer(0, RepartirDegats(attaquant, {{premier, 2}, {second, 1}}));
    verifier(surplus.etat().decisionAttendue == decision_repartition, "un bloqueur sans dégâts mortels : refus, décision attendue");
    Etat blesse = deuxBloqueurs({mot_cle_pietinement});
    blesse.objets[second].degatsMarques = 1;
    Partie avecBlesse = jusquAuxDegats(blesse);
    verifier(avecBlesse.appliquer(0, RepartirDegats(attaquant, {{premier, 2}, {second, 1}})).accepte, "dégâts déjà marqués comptés");
    verifier(avecBlesse.etat().joueurs[1].vie == 19, "surplus de 1 à Bob");
}

static void plusieursAttaquantsARepartir() {
    Etat etat = deuxBloqueurs({});
    int autre = creature(etat, 0, 2, 2, {});
    int troisieme = creature(etat, 1, 1, 1, {});
    int quatrieme = creature(etat, 1, 1, 1, {});
    etat.combat.push_back(Attaque{autre, 1, {troisieme, quatrieme}});
    Partie partie = jusquAuxDegats(etat);
    verifier(partie.appliquer(0, RepartirDegats(attaquant, {{premier, 2}, {second, 2}})).accepte, "premier attaquant réparti");
    verifier(partie.etat().decisionAttendue == decision_repartition && degatsRecus(partie, premier) == 0,
             "second attaquant encore attendu, rien infligé");
    verifier(partie.appliquer(0, RepartirDegats(autre, {{troisieme, 1}, {quatrieme, 1}})).accepte, "second attaquant réparti");
    verifier(degatsRecus(partie, premier) == 2 && degatsRecus(partie, quatrieme) == 1, "tous les dégâts infligés");
}

static void refusRepartition() {
    verifierRefus(deuxBloqueurs({}), 1, {{premier, 4}}, refus_pas_ta_decision, "refus : Bob ne répartit pas");
    verifierRefus(deuxBloqueurs({}), 0, {{premier, 5}, {second, -1}}, refus_repartition_invalide, "refus : dégâts négatifs");
    Etat etat = deuxBloqueurs({});
    int etranger = creature(etat, 1, 1, 1, {});
    verifierRefus(etat, 0, {{premier, 2}, {etranger, 2}}, refus_repartition_invalide, "refus : créature qui ne bloque pas");
    verifierRefus(deuxBloqueurs({}), 0, {{premier, 2}, {second, 1}}, refus_repartition_total, "refus : force pas entièrement répartie");
    verifierRefus(deuxBloqueurs({}), 0, {{premier, 3}, {second, 2}}, refus_repartition_total, "refus : plus que la force");
    verifierRefus(deuxBloqueurs({mot_cle_pietinement}), 0, {{premier, 2}, {second, 1}}, refus_repartition_letale,
                  "refus : piétinement sans dégâts mortels à chaque bloqueur");
}

static void refusRepartitionInutile() {
    Etat etat = finDesBloqueurs();
    attaquant = creature(etat, 0, 3, 3, {});
    premier = creature(etat, 1, 1, 1, {});
    second = creature(etat, 1, 2, 2, {});
    etat.combat = {Attaque{attaquant, 1, {premier}}, Attaque{creature(etat, 0, 1, 1, {}), 1, {second, creature(etat, 1, 1, 1, {})}}};
    Partie partie = jusquAuxDegats(etat);
    Resultat resultat = partie.appliquer(0, RepartirDegats(attaquant, {{premier, 3}}));
    verifier(!resultat.accepte && resultat.refus == refus_repartition_invalide, "refus : attaquant avec un seul bloqueur");
}

static void pietinementUnBloqueur() {
    Etat etat = finDesBloqueurs();
    int rhino = creature(etat, 0, 5, 5, {mot_cle_pietinement});
    int mur = creature(etat, 1, 0, 3, {});
    etat.combat = {Attaque{rhino, 1, {mur}}};
    Partie partie = jusquAuxDegats(etat);
    verifier(degatsRecus(partie, mur) == 3 && partie.etat().joueurs[1].vie == 18, "3 mortels au bloqueur, 2 à Bob");
}

static void pietinementEtContactMortel() {
    Etat etat = finDesBloqueurs();
    int serpent = creature(etat, 0, 4, 4, {mot_cle_pietinement, mot_cle_contact_mortel});
    int mur = creature(etat, 1, 0, 5, {});
    etat.combat = {Attaque{serpent, 1, {mur}}};
    Partie partie = jusquAuxDegats(etat);
    verifier(degatsRecus(partie, mur) == 1 && partie.etat().joueurs[1].vie == 17, "contact mortel : 1 suffit, 3 à Bob");
}

static void pietinementBloqueurParti() {
    Etat etat = finDesBloqueurs();
    int rhino = creature(etat, 0, 5, 5, {mot_cle_pietinement});
    int mur = ajouterObjet(etat, fabriquerCreature(0, 3, {}), 1, zone_cimetiere);
    etat.combat = {Attaque{rhino, 1, {mur}}};
    verifier(jusquAuxDegats(etat).etat().joueurs[1].vie == 15, "bloqueur parti : tout à Bob");
}

static void initiativeFrappeDAbord() {
    Etat etat = finDesBloqueurs();
    int chevalier = creature(etat, 0, 2, 2, {mot_cle_initiative});
    int ours = creature(etat, 1, 3, 3, {});
    etat.combat = {Attaque{chevalier, 1, {ours}}};
    Partie partie = jusquA(etat, etape_degats_initiative);
    verifier(degatsRecus(partie, ours) == 2 && degatsRecus(partie, chevalier) == 0, "initiative : seul le chevalier frappe");
    verifier(partie.etat().decisionAttendue == decision_priorite, "priorité dans l'étape d'initiative");
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().etape == etape_degats, "étape des dégâts");
    verifier(degatsRecus(partie, chevalier) == 3 && degatsRecus(partie, ours) == 2,
             "l'ours frappe ensuite, le chevalier ne frappe pas deux fois");
}

static void doubleInitiativeFrappeDeuxFois() {
    Etat etat = finDesBloqueurs();
    int duelliste = creature(etat, 0, 2, 2, {mot_cle_double_initiative});
    etat.combat = {Attaque{duelliste, 1}};
    Partie partie = jusquA(etat, etape_degats_initiative);
    verifier(partie.etat().joueurs[1].vie == 18, "premier coup");
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().joueurs[1].vie == 16, "second coup");
}

static void bloqueurAvecInitiative() {
    Etat etat = finDesBloqueurs();
    int ours = creature(etat, 0, 3, 3, {});
    int garde = creature(etat, 1, 1, 4, {mot_cle_initiative});
    etat.combat = {Attaque{ours, 1, {garde}}};
    Partie partie = jusquA(etat, etape_degats_initiative);
    verifier(degatsRecus(partie, ours) == 1 && degatsRecus(partie, garde) == 0, "bloqueur avec initiative frappe d'abord");
}

int main() {
    nonBloqueFrappeLeJoueur();
    bloqueEchangeDesDegats();
    bloqueurPartiAucunDegat();
    forceNulleNInfligeRien();
    degatsEffacesAuNettoyage();
    plusieursBloqueursAttendentLaRepartition();
    toutSurUnSeulBloqueur();
    pietinementAvecRepartition();
    plusieursAttaquantsARepartir();
    refusRepartition();
    refusRepartitionInutile();
    pietinementUnBloqueur();
    pietinementEtContactMortel();
    pietinementBloqueurParti();
    initiativeFrappeDAbord();
    doubleInitiativeFrappeDeuxFois();
    bloqueurAvecInitiative();
    return 0;
}
