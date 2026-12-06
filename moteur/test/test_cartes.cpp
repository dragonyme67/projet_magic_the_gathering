#include "Test.hpp"

static void testTypesDeCartes() {
    magic::Carte plaine;
    plaine.ligneType = "Basic Land — Plains";
    magic::Carte terrainLegendaire;
    terrainLegendaire.ligneType = "Legendary Land";
    magic::Carte nain;
    nain.ligneType = "Creature — Dwarf Soldier";
    magic::Carte vehicule;
    vehicule.ligneType = "Artifact — Vehicle";
    magic::Carte eclair;
    eclair.ligneType = "Instant";

    verifier(plaine.estTerrain() && !plaine.estCreature(), "un terrain de base est un terrain");
    verifier(terrainLegendaire.estTerrain(), "un terrain légendaire est un terrain");
    verifier(nain.estCreature() && !nain.estTerrain(), "une créature n'est pas un terrain");
    verifier(!vehicule.estCreature(), "un véhicule n'est pas une créature tant qu'il n'est pas piloté");
    verifier(!eclair.estTerrain() && !eclair.estCreature(), "un éphémère n'est ni terrain ni créature");
}

int main() {
    testTypesDeCartes();
    return resumer();
}
