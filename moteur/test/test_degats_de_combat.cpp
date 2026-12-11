#include "actions/PasserPriorite.hpp"
#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "codes/MotsCles.hpp"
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

static Partie jusquAuxDegats(const Etat& etat) {
    Partie partie(etat);
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().etape == etape_degats, "étape des dégâts");
    return partie;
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
    verifier(partie.etat().objets[mur].degatsMarques == 3, "bloqueur reçoit 3");
    verifier(partie.etat().objets[ours].degatsMarques == 1, "attaquant reçoit 1");
}

static void bloqueurPartiAucunDegat() {
    Etat etat = finDesBloqueurs();
    int ours = creature(etat, 0, 3, 3, {});
    int mur = ajouterObjet(etat, fabriquerCreature(1, 4, {}), 1, zone_cimetiere);
    etat.combat = {Attaque{ours, 1, {mur}}};
    Partie partie = jusquAuxDegats(etat);
    verifier(partie.etat().joueurs[1].vie == 20, "bloqueur parti : attaquant reste bloqué");
    verifier(partie.etat().objets[ours].degatsMarques == 0, "aucun dégât à l'attaquant");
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
    int ours = creature(etat, 0, 2, 2, {});
    etat.objets[ours].degatsMarques = 1;
    etat.objets[ours].blesseParContactMortel = true;
    Partie partie(etat);
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().tour == 2, "tour suivant");
    verifier(partie.etat().objets[ours].degatsMarques == 0 && !partie.etat().objets[ours].blesseParContactMortel, "dégâts effacés");
}

int main() {
    nonBloqueFrappeLeJoueur();
    bloqueEchangeDesDegats();
    bloqueurPartiAucunDegat();
    forceNulleNInfligeRien();
    degatsEffacesAuNettoyage();
    return 0;
}
