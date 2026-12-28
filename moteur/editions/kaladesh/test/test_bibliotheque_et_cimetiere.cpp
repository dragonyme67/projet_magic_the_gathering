// recherche, cartes regardées, exilées puis jouées, retour du cimetière
#include <algorithm>

#include "actions/JouerTerrain.hpp"
#include "codes/Refus.hpp"
#include "codes/Types.hpp"
#include "editions/kaladesh/test/Scenario.hpp"

static void attuneWithAetherChercheUnTerrainDeBase() {
    Etat etat = depart();
    int foret = ajouterObjet(etat, fabriquerCarte({type_de_base, type_terrain, type_foret}, ""), 0, zone_bibliotheque);
    ajouterObjet(etat, fabriquerCreature(1, 1, {}), 0, zone_bibliotheque);
    int sort = ajouterObjet(etat, carteDuSet("Attune with Aether"), 0, zone_main);
    Partie partie(etat);
    verifier(lancer(partie, sort).accepte, "lancé");
    toutResoudre(partie);
    const std::vector<int>& options = partie.etat().choix.options;
    verifier(std::find(options.begin(), options.end(), foret) != options.end(), "la forêt est proposée");
    repondre(partie, {foret}, "forêt");
    verifier(partie.etat().objets[foret].zone == zone_main && partie.etat().joueurs[0].energie == 2, "en main, {E}{E}");
}

static void glintNestCranePrendUnArtefact() {
    Etat etat = depart();
    int artefact = ajouterObjet(etat, fabriquerCarte({type_artefact}, "{1}"), 0, zone_bibliotheque);
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_bibliotheque);
    int grue = ajouterObjet(etat, carteDuSet("Glint-Nest Crane"), 0, zone_main);
    Partie partie(etat);
    verifier(lancer(partie, grue).accepte, "lancée");
    toutResoudre(partie);
    verifier(partie.etat().choix.options == std::vector<int>{artefact}, "seul l'artefact est proposé");
    repondre(partie, {artefact}, "artefact");
    verifier(partie.etat().objets[artefact].zone == zone_main && partie.etat().objets[ours].zone == zone_bibliotheque, "le reste au fond");
}

static void refurbishRemetUnArtefactEnJeu() {
    Etat etat = depart();
    int artefact = ajouterObjet(etat, fabriquerCarte({type_artefact}, "{8}"), 0, zone_cimetiere);
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_cimetiere);
    int sort = ajouterObjet(etat, carteDuSet("Refurbish"), 0, zone_main);
    Partie refuse(etat);
    verifier(lancer(refuse, sort, {Cible{false, ours}}).refus == refus_cible_type, "créature du cimetière refusée");
    Partie partie(etat);
    verifier(lancer(partie, sort, {Cible{false, artefact}}).accepte, "lancé");
    toutResoudre(partie);
    verifier(partie.etat().objets[artefact].zone == zone_champ_de_bataille, "artefact en jeu");
}

static void gontiJoueLaCarteAdverse() {
    Etat etat = depart();
    int ours = ajouterObjet(etat, fabriquerCarte({type_creature}, "{U}{U}"), 1, zone_bibliotheque);
    ajouterObjet(etat, fabriquerTerrain(), 1, zone_bibliotheque);
    int gonti = ajouterObjet(etat, carteDuSet("Gonti, Lord of Luxury"), 0, zone_main);
    etat.joueurs[0].mana = {0, 0, 6, 0, 0, 0};
    Partie partie(etat);
    verifier(lancer(partie, gonti).accepte, "lancé");
    toutResoudre(partie);
    if (partie.etat().choix.genre == choix_cible) repondre(partie, {-2}, "Bob visé");
    repondre(partie, {ours}, "carte exilée");
    verifier(partie.etat().objets[ours].zone == zone_exil && partie.etat().objets[ours].jouablePar == 0, "exilée, jouable par Alice");
    verifier(lancer(partie, ours).accepte, "payée avec du noir");
    verifier(partie.etat().pile.size() == 1 && partie.etat().pile[0].controleur == 0, "sort d'Alice");
}

static void sparkOfCreativityLaisseJouerLaCarte() {
    Etat etat = depart();
    int terrain = etat.dans(0, zone_bibliotheque)[0];
    int ours = ajouterEnJeu(etat, fabriquerCreature(2, 2, {}), 1);
    int sort = ajouterObjet(etat, carteDuSet("Spark of Creativity"), 0, zone_main);
    Partie partie(etat);
    verifier(lancer(partie, sort, {Cible{false, ours}}).accepte, "lancé");
    toutResoudre(partie);
    repondre(partie, {0}, "pas de dégâts");
    verifier(partie.appliquer(0, JouerTerrain(terrain)).accepte, "terrain exilé joué ce tour");
    verifier(partie.etat().objets[terrain].zone == zone_champ_de_bataille, "en jeu");
}

static void dubiousChallengePartageLesCreatures() {
    Etat etat = depart();
    int petite = ajouterObjet(etat, fabriquerCreature(1, 1, {}), 0, zone_bibliotheque);
    int grande = ajouterObjet(etat, fabriquerCreature(5, 5, {}), 0, zone_bibliotheque);
    int sort = ajouterObjet(etat, carteDuSet("Dubious Challenge"), 0, zone_main);
    Partie partie(etat);
    verifier(lancer(partie, sort, {Cible{true, 1}}).accepte, "lancé");
    toutResoudre(partie);
    repondre(partie, {petite, grande}, "deux créatures exilées");
    verifier(partie.etat().choix.joueur == 1, "Bob choisit");
    repondre(partie, {grande}, "Bob prend la grande");
    verifier(partie.etat().objets[grande].controleur == 1 && partie.etat().objets[grande].zone == zone_champ_de_bataille, "grande chez Bob");
    verifier(partie.etat().objets[petite].controleur == 0 && partie.etat().objets[petite].zone == zone_champ_de_bataille, "petite chez Alice");
}

static void wildestDreamsSExile() {
    Etat etat = depart();
    int premiere = ajouterObjet(etat, fabriquerCreature(1, 1, {}), 0, zone_cimetiere);
    int seconde = ajouterObjet(etat, fabriquerTerrain(), 0, zone_cimetiere);
    ajouterObjet(etat, fabriquerTerrain(), 0, zone_cimetiere);
    int sort = ajouterObjet(etat, carteDuSet("Wildest Dreams"), 0, zone_main);
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(sort, 2, 0)).accepte, "lancé, X = 2");
    repondre(partie, {premiere, seconde}, "deux cibles");
    verifier(partie.etat().objets[premiere].zone == zone_main && partie.etat().objets[seconde].zone == zone_main, "deux cartes en main");
    verifier(partie.etat().objets[sort].zone == zone_exil, "sort exilé");
}

int main() {
    attuneWithAetherChercheUnTerrainDeBase();
    glintNestCranePrendUnArtefact();
    refurbishRemetUnArtefactEnJeu();
    gontiJoueLaCarteAdverse();
    sparkOfCreativityLaisseJouerLaCarte();
    dubiousChallengePartageLesCreatures();
    wildestDreamsSExile();
    return 0;
}
