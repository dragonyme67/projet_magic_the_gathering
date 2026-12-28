// sorts et capacités payés avec des objets, de la vie ou une réduction
#include "actions/ActiverCapacite.hpp"
#include "codes/Refus.hpp"
#include "codes/Types.hpp"
#include "editions/kaladesh/test/Scenario.hpp"

static void cathartiqueReunionDefausseDeuxCartes() {
    Etat etat = depart();
    ajouterObjet(etat, fabriquerTerrain(), 0, zone_bibliotheque);
    ajouterObjet(etat, fabriquerTerrain(), 0, zone_bibliotheque);
    int sort = ajouterObjet(etat, carteDuSet("Cathartic Reunion"), 0, zone_main);
    int premiere = ajouterObjet(etat, fabriquerTerrain(), 0, zone_main);
    {
        Partie partie(etat);
        verifier(lancer(partie, sort).refus == refus_cout_impossible, "une seule autre carte en main : refusé");
    }
    int seconde = ajouterObjet(etat, fabriquerTerrain(), 0, zone_main);
    Partie partie(etat);
    verifier(lancer(partie, sort).accepte, "deux autres cartes : lancé");
    verifier(partie.etat().objets[premiere].zone == zone_cimetiere && partie.etat().objets[seconde].zone == zone_cimetiere, "défaussées au lancement");
    toutResoudre(partie);
    verifier(partie.etat().dans(0, zone_main).size() == 3, "trois cartes piochées");
}

static void eliminateSacrifieAutantQueDeCibles() {
    Etat etat = depart();
    int sacrifiee = ajouterEnJeu(etat, fabriquerCreature(1, 1, {}));
    int premiere = ajouterEnJeu(etat, fabriquerCreature(2, 2, {}), 1);
    int seconde = ajouterEnJeu(etat, fabriquerCreature(3, 3, {}), 1);
    int sort = ajouterObjet(etat, carteDuSet("Eliminate the Competition"), 0, zone_main);
    Partie partie(etat);
    verifier(lancer(partie, sort).accepte, "lancé");
    verifier(partie.etat().choix.genre == choix_cibles_libres && partie.etat().choix.max == 1, "une créature à sacrifier : une cible au plus");
    repondre(partie, {premiere}, "cible");
    verifier(partie.etat().objets[sacrifiee].zone == zone_cimetiere && partie.etat().objets[premiere].zone == zone_cimetiere, "sacrifiée et détruite");
    verifier(partie.etat().objets[seconde].zone == zone_champ_de_bataille, "l'autre reste en jeu");
}

static void morbidCuriosityCompteLePermanentSacrifie() {
    Etat etat = depart();
    ajouterObjet(etat, fabriquerTerrain(), 0, zone_bibliotheque);
    ajouterEnJeu(etat, fabriquerCarte({type_artefact}, "{2}"));
    int sort = ajouterObjet(etat, carteDuSet("Morbid Curiosity"), 0, zone_main);
    Partie partie(etat);
    verifier(lancer(partie, sort).accepte, "lancé");
    toutResoudre(partie);
    verifier(partie.etat().dans(0, zone_main).size() == 2, "valeur de mana 2 : deux cartes");
}

static void metalworkColossusCouteMoinsEtRevient() {
    Etat etat = depart();
    etat.joueurs[0].mana = std::vector<int>(nombre_de_couleurs, 0);
    for (const std::string& cout : {"{6}", "{5}"}) ajouterEnJeu(etat, fabriquerCarte({type_artefact}, cout));
    int enMain = ajouterObjet(etat, carteDuSet("Metalwork Colossus"), 0, zone_main);
    int auCimetiere = ajouterObjet(etat, carteDuSet("Metalwork Colossus"), 0, zone_cimetiere);
    Partie lance(etat);
    verifier(lancer(lance, enMain).accepte, "onze de moins : gratuit");
    Partie revient(etat);
    verifier(revient.appliquer(0, ActiverCapacite(auCimetiere, 1)).accepte, "activé depuis le cimetière");
    toutResoudre(revient);
    verifier(revient.etat().objets[auCimetiere].zone == zone_main && revient.etat().dans(0, zone_champ_de_bataille).empty(), "deux artefacts sacrifiés, revenu en main");
}

static void aetherfluxReservoirDemandeCinquanteVies() {
    Etat etat = depart();
    int reservoir = ajouterEnJeu(etat, carteDuSet("Aetherflux Reservoir"));
    Partie pauvre(etat);
    verifier(pauvre.appliquer(0, ActiverCapacite(reservoir, 1, 0, {Cible{true, 1}})).refus == refus_cout_impossible, "20 vies : refusé");
    etat.joueurs[0].vie = 51;
    Partie riche(etat);
    verifier(riche.appliquer(0, ActiverCapacite(reservoir, 1, 0, {Cible{true, 1}})).accepte, "51 vies : accepté");
    toutResoudre(riche);
    verifier(riche.etat().joueurs[0].vie == 1 && riche.etat().joueurs[1].aPerdu, "Bob perd");
}

static void underhandedDesignsDemandeDeuxArtefacts() {
    Etat etat = depart();
    int dessein = ajouterEnJeu(etat, carteDuSet("Underhanded Designs"));
    int ours = ajouterEnJeu(etat, fabriquerCreature(2, 2, {}), 1);
    ajouterEnJeu(etat, fabriquerCarte({type_artefact}, "{1}"));
    Partie partie(etat);
    verifier(partie.appliquer(0, ActiverCapacite(dessein, 1, 0, {Cible{false, ours}})).refus == refus_condition, "un seul artefact : refusé");
}

int main() {
    cathartiqueReunionDefausseDeuxCartes();
    eliminateSacrifieAutantQueDeCibles();
    morbidCuriosityCompteLePermanentSacrifie();
    metalworkColossusCouteMoinsEtRevient();
    aetherfluxReservoirDemandeCinquanteVies();
    underhandedDesignsDemandeDeuxArtefacts();
    return 0;
}
