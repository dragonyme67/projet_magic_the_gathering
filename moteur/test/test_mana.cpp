#include "Test.hpp"

static const int kBlanc = static_cast<int>(magic::Mana::Blanc);

static void testManaProductible() {
    magic::Carte plaine;
    plaine.texteOracle = "({T}: Add {W}.)";
    verifier(plaine.manaProductible().size() == 1 && plaine.manaProductible()[0] == magic::Mana::Blanc, "une plaine produit {W}");

    magic::Carte double_;
    double_.texteOracle = "This land enters tapped. / {T}: Add {B} or {G}.";
    verifier(double_.manaProductible().size() == 2 && double_.manaProductible()[1] == magic::Mana::Vert, "un terrain double produit {B} ou {G}");

    magic::Carte centre;
    centre.texteOracle = "When this land enters, you get {E}. / {T}: Add {C}. / {T}, Pay {E}: Add one mana of any color.";
    verifier(centre.manaProductible().size() == 1 && centre.manaProductible()[0] == magic::Mana::Incolore, "seule la première capacité compte");

    magic::Carte eclair;
    eclair.texteOracle = "Lightning deals 3 damage to any target.";
    verifier(eclair.manaProductible().empty(), "une carte sans capacité de mana n'en produit pas");
}

static void testCapaciteManaAjouteMana() {
    magic::Partie partie(creerDecksDeTerrains("Basic Land — Plains", "({T}: Add {W}.)"), 1);
    allerEn(partie, magic::Etape::Principale1);
    const magic::ObjetId terrain = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];

    magic::Resultat enMain = partie.appliquer(0, magic::Action::activerCapaciteMana(terrain));
    verifier(!enMain.accepte && enMain.regle == "mana_pas_en_jeu", "pas de mana depuis la main");

    partie.appliquer(0, magic::Action::jouerTerrain(terrain));
    magic::Resultat resultat = partie.appliquer(0, magic::Action::activerCapaciteMana(terrain));
    verifier(resultat.accepte, "activer un terrain en jeu est accepté");
    verifier(resultat.evenements.size() == 2 && resultat.evenements[1].regle == "produire_mana", "événement produire_mana");
    verifier(resultat.evenements[1].cause == resultat.evenements[0].id, "le mana est causé par l'engagement");
    verifier(partie.etat().joueurs[0].reserve[kBlanc] == 1, "un mana blanc en réserve");

    magic::Resultat deuxieme = partie.appliquer(0, magic::Action::activerCapaciteMana(terrain));
    verifier(!deuxieme.accepte && deuxieme.regle == "mana_deja_engage", "une source engagée ne produit pas deux fois");
    verifier(partie.etat().joueurs[0].reserve[kBlanc] == 1, "la réserve n'a pas changé");
}

static void testCapaciteManaSansMana() {
    magic::Partie partie(creerDecks(10, "Basic Land — Plains"), 1);
    allerEn(partie, magic::Etape::Principale1);
    const magic::ObjetId terrain = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];
    partie.appliquer(0, magic::Action::jouerTerrain(terrain));

    magic::Resultat resultat = partie.appliquer(0, magic::Action::activerCapaciteMana(terrain));
    verifier(!resultat.accepte && resultat.regle == "mana_aucune_capacite", "un terrain sans capacité de mana est refusé");
}

static void testTerrainDeuxCouleurs() {
    magic::Partie partie(creerDecksDeTerrains("Land", "{T}: Add {B} or {G}."), 1);
    allerEn(partie, magic::Etape::Principale1);
    const magic::ObjetId terrain = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];
    partie.appliquer(0, magic::Action::jouerTerrain(terrain));

    magic::Resultat sansChoix = partie.appliquer(0, magic::Action::activerCapaciteMana(terrain));
    verifier(!sansChoix.accepte && sansChoix.regle == "mana_a_choisir", "le choix de couleur est obligatoire");
    magic::Resultat impossible = partie.appliquer(0, magic::Action::activerCapaciteMana(terrain, magic::Mana::Rouge));
    verifier(!impossible.accepte && impossible.regle == "mana_impossible", "couleur non produite refusée");
    verifier(!partie.etat().objets[terrain].engage, "le terrain n'est pas engagé après un refus");

    verifier(partie.appliquer(0, magic::Action::activerCapaciteMana(terrain, magic::Mana::Vert)).accepte, "couleur valide acceptée");
    verifier(partie.etat().joueurs[0].reserve[static_cast<int>(magic::Mana::Vert)] == 1, "un mana vert en réserve");
}

static void testReserveVideeAuChangementDEtape() {
    magic::Partie partie(creerDecksDeTerrains("Basic Land — Plains", "({T}: Add {W}.)"), 1);
    allerEn(partie, magic::Etape::Principale1);
    const magic::ObjetId terrain = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];
    partie.appliquer(0, magic::Action::jouerTerrain(terrain));
    partie.appliquer(0, magic::Action::activerCapaciteMana(terrain));

    magic::Resultat suite = partie.appliquer(0, magic::Action::finDePhase());
    verifier(suite.evenements.size() == 3 && suite.evenements[2].regle == "vider_reserve", "événement vider_reserve");
    verifier(suite.evenements[2].cause == suite.evenements[1].id, "le vidage est causé par le début de l'étape");
    verifier(suite.evenements[2].parametres.at("mana") == 1, "un mana perdu");
    verifier(partie.etat().joueurs[0].reserve[kBlanc] == 0, "la réserve est vide");

    magic::Resultat suivante = partie.appliquer(0, magic::Action::finDePhase());
    verifier(suivante.evenements.size() == 2, "réserve déjà vide : pas d'événement de vidage");
}

static void testReserveVideeALaFinDuTour() {
    magic::Partie partie(creerDecksDeTerrains("Basic Land — Plains", "({T}: Add {W}.)"), 1);
    allerEn(partie, magic::Etape::Principale1);
    const magic::ObjetId terrain = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];
    partie.appliquer(0, magic::Action::jouerTerrain(terrain));
    partie.appliquer(0, magic::Action::activerCapaciteMana(terrain));

    partie.modeBac(true);
    partie.appliquer(0, magic::Action::finDuTour());
    verifier(partie.etat().joueurs[0].reserve[kBlanc] == 0, "la réserve est vidée à la fin du tour");
}

int main() {
    testManaProductible();
    testCapaciteManaAjouteMana();
    testCapaciteManaSansMana();
    testTerrainDeuxCouleurs();
    testReserveVideeAuChangementDEtape();
    testReserveVideeALaFinDuTour();
    return resumer();
}
