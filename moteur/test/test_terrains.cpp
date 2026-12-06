#include "Test.hpp"

static void testTerrainSelonLaPhase() {
    magic::Partie partie(creerDecks(10, "Basic Land — Plains"), 1);
    const magic::Joueur& alice = partie.etat().joueurs[0];
    const magic::ObjetId premier = alice.zone(magic::Zone::Main)[0];
    const magic::ObjetId second = alice.zone(magic::Zone::Main)[1];

    magic::Resultat entretien = partie.appliquer(0, magic::Action::jouerTerrain(premier));
    verifier(!entretien.accepte && entretien.regle == "terrain_hors_phase", "pas de terrain à l'entretien");

    allerEn(partie, magic::Etape::Attaquants);
    magic::Resultat horsPhase = partie.appliquer(0, magic::Action::jouerTerrain(premier));
    verifier(!horsPhase.accepte && horsPhase.refus == "On ne joue un terrain qu'en phase principale.", "pas de terrain pendant la phase des attaquants");
    verifier(horsPhase.regle == "terrain_hors_phase", "règle : terrain_hors_phase");

    allerEn(partie, magic::Etape::Principale2);
    verifier(partie.appliquer(0, magic::Action::jouerTerrain(premier)).accepte, "un terrain se joue en phase principale 2");
    verifier(!partie.appliquer(0, magic::Action::jouerTerrain(second)).accepte, "toujours un seul terrain par tour");
}

static void testJouerTerrain() {
    magic::Partie partie(creerDecks(10, "Basic Land — Plains"), 1);
    allerEn(partie, magic::Etape::Principale1);
    const magic::Joueur& alice = partie.etat().joueurs[0];
    const magic::ObjetId premier = alice.zone(magic::Zone::Main)[0];
    const magic::ObjetId second = alice.zone(magic::Zone::Main)[1];

    magic::Resultat resultat = partie.appliquer(0, magic::Action::jouerTerrain(premier));
    verifier(resultat.accepte, "jouer un terrain est accepté");
    verifier(resultat.evenements.size() == 1 && resultat.evenements[0].regle == "jouer_terrain", "événement jouer_terrain");
    verifier(partie.etat().objets[premier].zone == magic::Zone::ChampDeBataille, "le terrain arrive sur le champ de bataille");
    verifier(alice.zone(magic::Zone::Main).size() == 6, "la main perd une carte");
    verifier(alice.terrainsJoues == 1, "un terrain joué ce tour-ci");

    magic::Resultat deuxieme = partie.appliquer(0, magic::Action::jouerTerrain(second));
    verifier(!deuxieme.accepte, "un seul terrain par tour");
    verifier(deuxieme.refus == "Vous avez déjà joué un terrain ce tour-ci.", "message de refus");

    partie.modeBac(true);
    partie.appliquer(0, magic::Action::finDuTour());
    partie.appliquer(1, magic::Action::finDuTour());
    partie.modeBac(false);
    allerEn(partie, magic::Etape::Principale1);
    verifier(alice.terrainsJoues == 0, "le compteur est remis à zéro");
    verifier(partie.appliquer(0, magic::Action::jouerTerrain(second)).accepte, "un nouveau terrain au tour suivant");
}

static void testJouerTerrainRefuse() {
    magic::Partie partie(creerDecks(10, "Creature — Bear"), 1);
    allerEn(partie, magic::Etape::Principale1);
    const magic::Joueur& alice = partie.etat().joueurs[0];
    const magic::ObjetId creature = alice.zone(magic::Zone::Main)[0];
    const magic::ObjetId enBibliotheque = alice.zone(magic::Zone::Bibliotheque)[0];
    const magic::ObjetId carteDeBob = partie.etat().joueurs[1].zone(magic::Zone::Main)[0];

    magic::Resultat pasUnTerrain = partie.appliquer(0, magic::Action::jouerTerrain(creature));
    verifier(!pasUnTerrain.accepte && pasUnTerrain.refus == "Cette carte n'est pas un terrain.", "une créature n'est pas un terrain");

    magic::Resultat pasEnMain = partie.appliquer(0, magic::Action::jouerTerrain(enBibliotheque));
    verifier(!pasEnMain.accepte && pasEnMain.refus == "Ce terrain n'est pas dans votre main.", "une carte de la bibliothèque est refusée");

    magic::Resultat autreMain = partie.appliquer(0, magic::Action::jouerTerrain(carteDeBob));
    verifier(!autreMain.accepte && autreMain.refus == "Ce terrain n'est pas dans votre main.", "la carte de l'adversaire est refusée");

    magic::Resultat inconnue = partie.appliquer(0, magic::Action::jouerTerrain(999));
    verifier(!inconnue.accepte && inconnue.regle == "objet_inconnu", "une carte inconnue est refusée");

    verifier(alice.zone(magic::Zone::Main).size() == 7, "la main ne change pas");
    verifier(alice.terrainsJoues == 0, "aucun terrain n'est compté");
    const int total = partie.journal().size();
    verifier(partie.journal()[total - 1].type == "refus" && partie.journal()[total - 4].type == "refus", "les 4 refus sont notés dans le journal");
    verifier(partie.journal()[total - 1].source == "arbitre", "un refus est un événement de l'arbitre");
    verifier(partie.journal()[total - 5].type == "debut_etape", "aucun autre événement avant eux");
}

int main() {
    testTerrainSelonLaPhase();
    testJouerTerrain();
    testJouerTerrainRefuse();
    return resumer();
}
