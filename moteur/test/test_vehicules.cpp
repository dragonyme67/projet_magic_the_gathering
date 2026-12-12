#include "actions/DeclarerAttaquants.hpp"
#include "actions/DeclarerBloqueurs.hpp"
#include "actions/PasserPriorite.hpp"
#include "actions/Piloter.hpp"
#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "codes/Refus.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static int skiff = 0;
static int ours = 0;
static int express = 0;
static int oursDeBob = 0;

static Etat depart() {
    Etat etat = etatDeDepart();
    etat.tour = 3;
    etat.etape = etape_principale_1;
    skiff = ajouterObjet(etat, carteDuSet("Sky Skiff"), 0, zone_champ_de_bataille);
    express = ajouterObjet(etat, carteDuSet("Aradara Express"), 0, zone_champ_de_bataille);
    ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    oursDeBob = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    return etat;
}

static bool estCreature(const Partie& partie, int objet) {
    std::vector<Caracteristiques> caracteristiques = partie.caracteristiques();
    for (int type : caracteristiques[objet].types) {
        if (type == type_creature) return true;
    }
    return false;
}

static void refuse(const Etat& etat, int joueur, const Piloter& action, int refus, int valeur, const std::string& message) {
    Resultat resultat = Partie(etat).essayer(joueur, action);
    verifier(!resultat.accepte && resultat.refus == refus && resultat.valeurDuRefus == valeur, message + " (refus " + std::to_string(resultat.refus) + ")");
}

static void refus() {
    Etat etat = depart();
    refuse(etat, 1, Piloter(skiff, {ours}), refus_pas_ta_priorite, 0, "sans la priorité");
    refuse(etat, 0, Piloter(ours, {}), refus_pas_un_vehicule, 0, "pas un véhicule");
    refuse(etat, 0, Piloter(skiff, {oursDeBob}), refus_equipage_invalide, oursDeBob, "créature adverse");
    refuse(etat, 0, Piloter(skiff, {skiff}), refus_equipage_invalide, skiff, "lui-même");
    refuse(etat, 0, Piloter(skiff, {express}), refus_equipage_invalide, express, "véhicule non piloté : pas une créature");
    refuse(etat, 0, Piloter(skiff, {ours, ours}), refus_equipage_invalide, ours, "deux fois la même");
    refuse(etat, 0, Piloter(express, {ours}), refus_equipage_trop_faible, 2, "Crew 4 avec 2 de force");
    etat.objets[ours].engage = true;
    refuse(etat, 0, Piloter(skiff, {ours}), refus_equipage_invalide, ours, "engagée");
}

// 702.122 : équipage engagé, capacité sur la pile ; créature jusqu'à la fin du tour, elle peut attaquer
static void piloter() {
    Partie partie(depart());
    verifier(!estCreature(partie, skiff), "véhicule seul : pas une créature");
    verifier(partie.appliquer(0, Piloter(skiff, {ours})).accepte, "piloté");
    verifier(partie.etat().objets[ours].engage && partie.etat().pile.size() == 1, "ours engagé, capacité sur la pile");
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().pile.empty() && estCreature(partie, skiff), "créature");
    for (int i = 0; i < 6 && partie.etat().decisionAttendue != decision_attaquants; i++) partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
    verifier(partie.appliquer(0, DeclarerAttaquants({Lien{skiff, 1}})).accepte, "attaque");
    for (int i = 0; i < 30 && partie.etat().tour == 3; i++) {
        if (partie.etat().decisionAttendue == decision_bloqueurs) partie.appliquer(1, DeclarerBloqueurs({}));
        else partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
    }
    verifier(partie.etat().joueurs[1].vie == 18, "2 dégâts");
    verifier(partie.etat().tour == 4 && !estCreature(partie, skiff) && partie.etat().effets.empty(), "plus une créature au tour suivant");
}

static void nonPilote() {
    Etat etat = depart();
    etat.etape = etape_attaquants;
    etat.decisionAttendue = decision_attaquants;
    verifier(!Partie(etat).essayer(0, DeclarerAttaquants({Lien{skiff, 1}})).accepte, "non piloté : n'attaque pas");
}

int main() {
    refus();
    piloter();
    nonPilote();
    return 0;
}
