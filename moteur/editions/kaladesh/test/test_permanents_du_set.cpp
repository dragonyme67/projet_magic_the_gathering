// déclencheurs, interdictions et règles permanentes des cartes du set
#include <algorithm>

#include "actions/ActiverCapacite.hpp"
#include "actions/DeclarerAttaquants.hpp"
#include "actions/JouerTerrain.hpp"
#include "actions/Piloter.hpp"
#include "cartes/CapaciteActivee.hpp"
#include "cartes/CapaciteLoyaute.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Refus.hpp"
#include "codes/Types.hpp"
#include "editions/kaladesh/test/Scenario.hpp"

static bool aLeMotCle(const Partie& partie, int objet, int motCle) {
    const std::vector<int> motsCles = partie.caracteristiques()[objet].motsCles;
    return std::find(motsCles.begin(), motsCles.end(), motCle) != motsCles.end();
}

static void trustyCompanionNAttaquePasSeul() {
    Etat etat = departAttaque(0);
    int hyene = ajouterEnJeu(etat, carteDuSet("Trusty Companion"));
    int ours = ajouterEnJeu(etat, fabriquerCreature(2, 2, {}));
    Partie partie(etat);
    verifier(partie.appliquer(0, DeclarerAttaquants({Lien{hyene, 1}})).refus == refus_attaquant_seul, "seul : refusé");
    verifier(partie.appliquer(0, DeclarerAttaquants({Lien{hyene, 1}, Lien{ours, 1}})).accepte, "à deux : accepté");
}

static void revokePrivilegesInterditLAttaque() {
    Etat etat = departAttaque(0);
    int ours = ajouterEnJeu(etat, fabriquerCreature(2, 2, {}));
    int aura = ajouterEnJeu(etat, carteDuSet("Revoke Privileges"), 1);
    etat.objets[aura].attacheA = ours;
    Partie partie(etat);
    verifier(partie.appliquer(0, DeclarerAttaquants({Lien{ours, 1}})).refus == refus_attaquant_interdit, "refusé");
}

static void gearshiftAceDonneInitiative() {
    Etat etat = depart();
    int as = ajouterEnJeu(etat, carteDuSet("Gearshift Ace"));
    int vehicule = ajouterEnJeu(etat, carteDuSet("Smuggler's Copter"));
    Partie partie(etat);
    verifier(partie.appliquer(0, Piloter(vehicule, {as})).accepte, "piloté");
    toutResoudre(partie);
    verifier(aLeMotCle(partie, vehicule, mot_cle_initiative), "le véhicule a l'initiative");
}

static void authorityOfTheConsulsEngageLesCreaturesAdverses() {
    Etat etat = depart();
    ajouterEnJeu(etat, carteDuSet("Authority of the Consuls"), 1);
    int ours = ajouterObjet(etat, carteDuSet("Toolcraft Exemplar"), 0, zone_main);
    Partie partie(etat);
    lancer(partie, ours);
    toutResoudre(partie);
    verifier(partie.etat().objets[ours].engage && partie.etat().joueurs[1].vie == 21, "engagée, Bob gagne 1 vie");
}

static void foundryInspectorReduitLeCout() {
    Etat etat = depart();
    etat.joueurs[0].mana = {0, 0, 0, 0, 0, 1};
    ajouterEnJeu(etat, carteDuSet("Foundry Inspector"));
    int artefact = ajouterObjet(etat, fabriquerCarte({type_artefact}, "{2}"), 0, zone_main);
    Partie partie(etat);
    verifier(lancer(partie, artefact).accepte, "{2} payé {1}");
}

static void deadlockTrapBloqueLesCapacites() {
    Etat etat = depart();
    etat.joueurs[0].energie = 1;
    int piege = ajouterEnJeu(etat, carteDuSet("Deadlock Trap"));
    int guide = ajouterEnJeu(etat, carteDuSet("Ghirapur Guide"));
    int activee = -1;
    for (int rang = 0; rang < etat.objets[piege].carte->capacites.size(); rang++) {
        if (dynamic_cast<const CapaciteActivee*>(etat.objets[piege].carte->capacites[rang].get()) != nullptr) activee = rang;
    }
    Partie partie(etat);
    verifier(partie.appliquer(0, ActiverCapacite(piege, activee, 0, {Cible{false, guide}})).accepte, "piège activé");
    toutResoudre(partie);
    verifier(partie.etat().objets[guide].engage, "créature engagée");
    verifier(partie.appliquer(0, ActiverCapacite(guide, 0, 0, {Cible{false, guide}})).refus == refus_capacite_bloquee, "sa capacité est refusée");
}

static void unEmblemeSeDeclenche() {
    Etat etat = depart();
    int nissa = ajouterEnJeu(etat, carteDuSet("Nissa, Vital Force"));
    etat.objets[nissa].loyaute = 6;
    int terrain = ajouterObjet(etat, fabriquerTerrain(), 0, zone_main);
    const int objets = etat.objets.size();
    int ultime = -1;
    for (int rang = 0; rang < etat.objets[nissa].carte->capacites.size(); rang++) {
        const CapaciteLoyaute* loyaute = dynamic_cast<const CapaciteLoyaute*>(etat.objets[nissa].carte->capacites[rang].get());
        if (loyaute != nullptr && loyaute->cout() == -6) ultime = rang;
    }
    Partie partie(etat);
    verifier(partie.appliquer(0, ActiverCapacite(nissa, ultime)).accepte, "-6");
    toutResoudre(partie);
    verifier(partie.etat().objets.size() == objets + 1 && partie.etat().objets[objets].zone == zone_commandement, "emblème en zone de commandement");
    verifier(partie.appliquer(0, JouerTerrain(terrain)).accepte, "terrain joué");
    toutResoudre(partie);
    repondre(partie, {1}, "pioche");
    verifier(partie.etat().dans(0, zone_main).size() == 1, "une carte piochée");
}

static void dovinLimiteLeDegagement() {
    Etat etat = depart();
    etat.joueurs[0].mana = std::vector<int>(nombre_de_couleurs, 0);
    int dovin = ajouterEnJeu(etat, carteDuSet("Dovin Baan"));
    etat.objets[dovin].loyaute = 7;
    std::vector<int> terrains;
    for (int terrain = 0; terrain < 3; terrain++) {
        terrains.push_back(ajouterEnJeu(etat, fabriquerTerrain(), 1));
        etat.objets[terrains.back()].engage = true;
    }
    ajouterObjet(etat, fabriquerTerrain(), 1, zone_bibliotheque);
    Partie partie(etat);
    verifier(partie.appliquer(0, ActiverCapacite(dovin, 2)).accepte, "-7");
    toutResoudre(partie);
    for (int passe = 0; passe < 60 && partie.etat().choix.genre != choix_a_degager; passe++) {
        neRienFaire(partie);
    }
    verifier(partie.etat().choix.joueur == 1 && partie.etat().choix.max == 2, "Bob choisit deux permanents");
    verifier(partie.appliquer(1, Choisir({terrains[0], terrains[1]})).accepte, "choix accepté");
    verifier(!partie.etat().objets[terrains[0]].engage && partie.etat().objets[terrains[2]].engage, "le troisième reste engagé");
}

int main() {
    trustyCompanionNAttaquePasSeul();
    revokePrivilegesInterditLAttaque();
    gearshiftAceDonneInitiative();
    authorityOfTheConsulsEngageLesCreaturesAdverses();
    foundryInspectorReduitLeCout();
    deadlockTrapBloqueLesCapacites();
    unEmblemeSeDeclenche();
    dovinLimiteLeDegagement();
    return 0;
}
