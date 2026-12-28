// cartes avec une règle à leur nom, dans editions/kaladesh/regles/8x
#include "actions/ActiverCapacite.hpp"
#include "codes/Refus.hpp"
#include "codes/Types.hpp"
#include "editions/kaladesh/test/Scenario.hpp"

static int marqueurs(const Partie& partie, int objet) {
    int nombre = 0;
    for (const Compteur& compteur : partie.etat().objets[objet].compteurs) {
        if (compteur.force == 1) nombre += compteur.nombre;
    }
    return nombre;
}

static void aetherbornMarauderDeplaceDesMarqueurs() {
    Etat etat = depart();
    int ours = ajouterEnJeu(etat, fabriquerCreature(2, 2, {}));
    etat.objets[ours].compteurs = {Compteur{1, 1, 2}};
    int maraudeur = ajouterObjet(etat, carteDuSet("Aetherborn Marauder"), 0, zone_main);
    Partie partie(etat);
    lancer(partie, maraudeur);
    toutResoudre(partie);
    repondre(partie, {ours}, "premier marqueur");
    repondre(partie, {}, "un seul suffit");
    verifier(marqueurs(partie, ours) == 1 && marqueurs(partie, maraudeur) == 1, "un marqueur déplacé");
}

static void lostLegacyExileLesCartesDuMemeNom() {
    Etat etat = depart();
    std::shared_ptr<const Carte> nommee = carteDuSet("Lathnu Hellion");
    int enMain = ajouterObjet(etat, nommee, 1, zone_main);
    int auCimetiere = ajouterObjet(etat, nommee, 1, zone_cimetiere);
    int autre = ajouterObjet(etat, carteDuSet("Pia Nalaar"), 1, zone_bibliotheque);
    int sort = ajouterObjet(etat, carteDuSet("Lost Legacy"), 0, zone_main);
    Partie partie(etat);
    verifier(lancer(partie, sort, {Cible{true, 1}}).accepte, "lancé");
    toutResoudre(partie);
    for (int option : partie.etat().choix.options) {
        if (partie.etat().objets[option].carte == nommee) {
            repondre(partie, {option}, "nom choisi");
            break;
        }
    }
    if (partie.etat().decisionAttendue == decision_choix) repondre(partie, partie.etat().choix.options, "toutes les cartes du nom");
    verifier(partie.etat().objets[enMain].zone == zone_exil && partie.etat().objets[auCimetiere].zone == zone_exil, "deux exilées");
    verifier(partie.etat().objets[autre].zone == zone_main, "une exilée de la main : une piochée");
}

static void madcapExperimentReveleJusquALArtefact() {
    Etat etat = depart();
    ajouterObjet(etat, fabriquerCreature(1, 1, {}), 0, zone_bibliotheque);
    int artefact = ajouterObjet(etat, fabriquerCarte({type_artefact}, "{9}"), 0, zone_bibliotheque);
    int sort = ajouterObjet(etat, carteDuSet("Madcap Experiment"), 0, zone_main);
    Partie partie(etat);
    lancer(partie, sort);
    toutResoudre(partie);
    verifier(partie.etat().objets[artefact].zone == zone_champ_de_bataille && partie.etat().joueurs[0].vie == 17, "troisième carte : 3 dégâts");
}

static void animationModuleAjouteUnMarqueur() {
    Etat etat = depart();
    int module = ajouterEnJeu(etat, carteDuSet("Animation Module"));
    etat.joueurs[1].energie = 1;
    Partie partie(etat);
    verifier(partie.appliquer(0, ActiverCapacite(module, 1, 0, {Cible{true, 1}})).accepte, "Bob visé");
    toutResoudre(partie);
    if (partie.etat().decisionAttendue == decision_choix) repondre(partie, partie.etat().choix.options, "énergie");
    verifier(partie.etat().joueurs[1].energie == 2, "une énergie de plus");
}

static void panharmoniconDoubleLArrivee() {
    Etat etat = depart();
    ajouterEnJeu(etat, carteDuSet("Panharmonicon"));
    int sage = ajouterObjet(etat, carteDuSet("Sage of Shaila's Claim"), 0, zone_main);
    Partie partie(etat);
    lancer(partie, sage);
    toutResoudre(partie);
    verifier(partie.etat().joueurs[0].energie == 6, "deux fois {E}{E}{E}");
}

static void capturedByTheConsulateDetourneLeSort() {
    Etat etat = depart();
    int capturee = ajouterEnJeu(etat, fabriquerCreature(4, 4, {}));
    int ours = ajouterEnJeu(etat, fabriquerCreature(2, 2, {}));
    int aura = ajouterEnJeu(etat, carteDuSet("Captured by the Consulate"), 1);
    etat.objets[aura].attacheA = capturee;
    int sort = ajouterObjet(etat, carteDuSet("Built to Last"), 0, zone_main);
    Partie partie(etat);
    lancer(partie, sort, {Cible{false, ours}});
    toutResoudre(partie);
    verifier(partie.caracteristiques()[capturee].force == 6 && partie.caracteristiques()[ours].force == 2, "cible changée");
}

static void midnightOilReduitLaMain() {
    Etat etat = depart();
    int huile = ajouterObjet(etat, carteDuSet("Midnight Oil"), 0, zone_main);
    Partie partie(etat);
    lancer(partie, huile);
    toutResoudre(partie);
    const std::vector<Compteur>& compteurs = partie.etat().objets[huile].compteurs;
    verifier(compteurs.size() == 1 && compteurs[0].force == 0 && compteurs[0].endurance == 0 && compteurs[0].nombre == 7, "sept marqueurs « heure »");
    Etat fin = partie.etat();
    fin.objets[huile].compteurs[0].nombre = 1;
    for (int carte = 0; carte < 3; carte++) ajouterObjet(fin, fabriquerTerrain(), 0, zone_main);
    fin.etape = etape_fin;
    Partie nettoyage(fin);
    nettoyage.appliquer(0, PasserPriorite());
    nettoyage.appliquer(1, PasserPriorite());
    verifier(nettoyage.etat().choix.genre == choix_defausse && nettoyage.etat().choix.min == 2, "une carte gardée sur trois");
}

int main() {
    aetherbornMarauderDeplaceDesMarqueurs();
    lostLegacyExileLesCartesDuMemeNom();
    madcapExperimentReveleJusquALArtefact();
    animationModuleAjouteUnMarqueur();
    panharmoniconDoubleLArrivee();
    capturedByTheConsulateDetourneLeSort();
    midnightOilReduitLaMain();
    return 0;
}
