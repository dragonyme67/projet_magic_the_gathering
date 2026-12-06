#include "Test.hpp"

#include "magic/ArbitreChr.hpp"

// L'arbitre CHR n'est plus branché par défaut : ce test vérifie que le contrat tient toujours
static void testTerrainHorsPhase() {
    magic::Etat etat;
    etat.joueurs.resize(2);
    magic::Carte plaine;
    plaine.ligneType = "Basic Land — Plains";
    const magic::ObjetId terrain = etat.creerObjet(std::make_shared<const magic::Carte>(plaine), 0, magic::Zone::Main);
    magic::ArbitreChr arbitre;

    verifier(!arbitre.valider(etat, 0, magic::Action::jouerTerrain(terrain)).refuse(), "un terrain se joue en phase principale");
    etat.etape = magic::Etape::Attaquants;
    verifier(arbitre.valider(etat, 0, magic::Action::jouerTerrain(terrain)).regle == "terrain_hors_phase",
             "un terrain ne se joue pas hors des phases principales");
    verifier(arbitre.valider(etat, 1, magic::Action::jouerTerrain(terrain)).regle == "pas_son_tour", "pas son tour");
}

static void testPartieAvecArbitreChr() {
    magic::Partie partie(creerDecks(10, "Basic Land — Plains"), 1, std::make_unique<magic::ArbitreChr>());
    allerEn(partie, magic::Etape::Principale1);
    const magic::ObjetId terrain = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];

    verifier(partie.appliquer(0, magic::Action::jouerTerrain(terrain)).accepte, "Partie accepte un terrain avec l'arbitre CHR");
    verifier(partie.appliquer(0, magic::Action::piocher()).regle == "pioche_manuelle", "l'arbitre CHR refuse la pioche manuelle");
}

int main() {
    testTerrainHorsPhase();
    testPartieAvecArbitreChr();
    return resumer();
}
