#include <iostream>
#include <string>
#include <vector>

#include "magic/Partie.hpp"

static int echecs = 0;

static void verifier(bool condition, const std::string& message) {
    if (!condition) {
        std::cout << "ECHEC : " << message << std::endl;
        ++echecs;
    }
}

static std::vector<magic::Deck> creerDecks(int cartesParDeck = 10, const std::string& ligneType = "") {
    std::vector<magic::Deck> decks(2);
    decks[0].joueur = "Alice";
    decks[1].joueur = "Bob";
    for (int i = 0; i < cartesParDeck; ++i) {
        magic::Carte carte;
        carte.nom = "Carte" + std::to_string(i);
        carte.ligneType = ligneType;
        decks[0].cartes.push_back(carte);
        decks[1].cartes.push_back(carte);

    }
    return decks;
}

static void testFinDePhase() {
    magic::Partie partie(creerDecks(), 1);

    magic::Resultat premiere = partie.appliquer(0, magic::Action::finDePhase());
    verifier(premiere.accepte, "terminer la phase principale 1 est accepté");
    verifier(partie.etat().phase == magic::Phase::Attaquants, "on passe à la phase des attaquants");
    verifier(premiere.evenements.size() == 1 && premiere.evenements[0].regle == "fin_de_phase", "événement fin_de_phase");
    verifier(partie.etat().joueurAttendu == 0, "Alice reste attendue");

    partie.appliquer(0, magic::Action::finDePhase());
    verifier(partie.etat().phase == magic::Phase::Principale2, "sans attaque, on passe à la phase principale 2");

    magic::Resultat fin = partie.appliquer(0, magic::Action::finDePhase());
    verifier(fin.accepte, "terminer la phase principale 2 est accepté");
    verifier(!fin.evenements.empty() && fin.evenements[0].regle == "fin_du_tour", "la fin de la phase principale 2 termine le tour");
    verifier(partie.etat().joueurActif == 1, "le tour passe à Bob");
    verifier(partie.etat().phase == magic::Phase::Principale1, "Bob commence en phase principale 1");
}

static void testFinDePhasePasSonTour() {
    magic::Partie partie(creerDecks(), 1);

    magic::Resultat resultat = partie.appliquer(1, magic::Action::finDePhase());
    verifier(!resultat.accepte && resultat.refus == "Ce n'est pas votre tour.", "Bob ne peut pas terminer la phase d'Alice");
    verifier(partie.etat().phase == magic::Phase::Principale1, "la phase ne change pas");
}

static void testTerrainSelonLaPhase() {
    magic::Partie partie(creerDecks(10, "Basic Land — Plains"), 1);
    const magic::Joueur& alice = partie.etat().joueurs[0];
    const magic::ObjetId premier = alice.zone(magic::Zone::Main)[0];
    const magic::ObjetId second = alice.zone(magic::Zone::Main)[1];

    partie.appliquer(0, magic::Action::finDePhase());  // phase des attaquants
    magic::Resultat horsPhase = partie.appliquer(0, magic::Action::jouerTerrain(premier));
    verifier(!horsPhase.accepte && horsPhase.refus == "On ne joue un terrain qu'en phase principale.", "pas de terrain pendant la phase des attaquants");

    partie.appliquer(0, magic::Action::finDePhase());  // phase principale 2
    verifier(partie.appliquer(0, magic::Action::jouerTerrain(premier)).accepte, "un terrain se joue en phase principale 2");
    verifier(!partie.appliquer(0, magic::Action::jouerTerrain(second)).accepte, "toujours un seul terrain par tour");
}


static void testJouerTerrain() {
    magic::Partie partie(creerDecks(10, "Basic Land — Plains"), 1);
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

    partie.appliquer(0, magic::Action::finDuTour());  // tour de Bob
    partie.appliquer(1, magic::Action::finDuTour());  // tour d'Alice
    verifier(alice.terrainsJoues == 0, "le compteur est remis à zéro");
    verifier(partie.appliquer(0, magic::Action::jouerTerrain(second)).accepte, "un nouveau terrain au tour suivant");
}

static void testJouerTerrainRefuse() {
    magic::Partie partie(creerDecks(10, "Creature — Bear"), 1);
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
    verifier(!inconnue.accepte && inconnue.refus == "Ce terrain n'est pas dans votre main.", "une carte inconnue est refusée");

    verifier(alice.zone(magic::Zone::Main).size() == 7, "la main ne change pas");
    verifier(alice.terrainsJoues == 0, "aucun terrain n'est compté");
    verifier(partie.journal().size() == 2, "le journal ne change pas");
}

static void testTerrainHorsPhase() {
    magic::Etat etat;
    etat.joueurs.resize(2);
    magic::Carte plaine;
    plaine.ligneType = "Basic Land — Plains";
    const magic::ObjetId terrain = etat.creerObjet(std::make_shared<const magic::Carte>(plaine), 0, magic::Zone::Main);
    magic::ArbitreChr arbitre;

    verifier(arbitre.valider(etat, 0, magic::Action::jouerTerrain(terrain)).empty(), "un terrain se joue en phase principale");
    etat.phase = magic::Phase::Attaquants;
    verifier(arbitre.valider(etat, 0, magic::Action::jouerTerrain(terrain)) == "On ne joue un terrain qu'en phase principale.",
             "un terrain ne se joue pas hors des phases principales");
}



static void testDegagementAuDebutDuTour() {
    magic::Partie partie(creerDecks(), 1);
    partie.appliquer(0, magic::Action::finDuTour());  // tour de Bob
    const magic::ObjetId carte = partie.etat().joueurs[1].zone(magic::Zone::Main)[0];
    partie.appliquer(1, magic::Action::deplacer(carte, magic::Zone::ChampDeBataille));
    partie.appliquer(1, magic::Action::engager(carte));
    verifier(partie.etat().objets[carte].engage, "la carte de Bob est engagée");

    partie.appliquer(1, magic::Action::finDuTour());  // tour d'Alice
    verifier(partie.etat().objets[carte].engage, "elle reste engagée pendant le tour d'Alice");

    magic::Resultat fin = partie.appliquer(0, magic::Action::finDuTour());  // tour de Bob
    verifier(!partie.etat().objets[carte].engage, "elle est dégagée au début du tour de Bob");
    verifier(fin.evenements.size() == 3 && fin.evenements[1].regle == "degagement", "événement de dégagement");
    verifier(fin.evenements[1].parametres.at("cartes") == 1, "une carte dégagée");
}


static void testMiseEnPlace() {
    magic::Partie partie(creerDecks(), 1);

    for (int joueur = 0; joueur < 2; ++joueur) {
        const magic::Joueur& j = partie.etat().joueurs[joueur];
        verifier(j.zone(magic::Zone::Main).size() == 7, "la main de départ compte 7 cartes");
        verifier(j.zone(magic::Zone::Bibliotheque).size() == 3, "il reste 3 cartes dans la bibliothèque");
    }
    verifier(partie.journal().size() == 2, "un événement de mise en place par joueur");
    verifier(partie.journal()[0].regle == "mise_en_place", "règle de l'événement de mise en place");
    verifier(partie.journal()[0].parametres.at("cartes") == 7, "paramètre cartes : 7 cartes piochées");
    verifier(partie.etat().phase == magic::Phase::Principale1, "la partie démarre en phase principale 1");
    verifier(partie.etat().joueurAttendu == 0, "Alice est attendue");
}

static void testPiocherManuelleRefusee() {
    magic::Partie partie(creerDecks(), 1);
    const magic::Joueur& alice = partie.etat().joueurs[0];

    magic::Resultat resultat = partie.appliquer(0, magic::Action::piocher());
    verifier(!resultat.accepte, "la pioche manuelle est refusée");
    verifier(resultat.refus == "La pioche se fait au début du tour.", "message de refus");
    verifier(resultat.evenements.empty(), "aucun événement");
    verifier(alice.zone(magic::Zone::Main).size() == 7, "la main ne change pas");
    verifier(partie.journal().size() == 2, "le journal ne change pas");
}


static void testPasSonTour() {
    magic::Partie partie(creerDecks(), 1);
    const magic::Joueur& bob = partie.etat().joueurs[1];

    magic::Resultat resultat = partie.appliquer(1, magic::Action::piocher());
    verifier(!resultat.accepte, "Bob ne peut pas piocher pendant le tour d'Alice");
    verifier(resultat.refus == "Ce n'est pas votre tour.", "message de refus");
    verifier(bob.zone(magic::Zone::Main).size() == 7, "la main de Bob ne change pas");
}

static void testPiocheAutomatiqueBibliothequeVide() {
    magic::Partie partie(creerDecks(7), 1);  // bibliothèques vides après la mise en place

    magic::Resultat fin = partie.appliquer(0, magic::Action::finDuTour());
    verifier(fin.accepte, "la fin du tour est acceptée");
    verifier(fin.evenements.size() == 1, "pas de pioche : la bibliothèque de Bob est vide");
    verifier(partie.etat().joueurs[1].zone(magic::Zone::Main).size() == 7, "la main de Bob ne change pas");
}


static void testFinDuTour() {
    magic::Partie partie(creerDecks(), 1);

    magic::Resultat fin = partie.appliquer(0, magic::Action::finDuTour());
    verifier(fin.accepte, "la fin du tour est acceptée");
    verifier(fin.evenements.size() == 2, "la fin du tour note aussi la pioche automatique de Bob");
    verifier(fin.evenements[0].regle == "fin_du_tour", "premier événement : la fin du tour");
    verifier(fin.evenements[1].regle == "piocher", "deuxième événement : la pioche de Bob");
    verifier(fin.evenements[1].cause == fin.evenements[0].id, "la pioche a pour cause la fin du tour");
    verifier(partie.etat().joueurs[1].zone(magic::Zone::Main).size() == 8, "Bob a pioché : 8 cartes en main");
    verifier(partie.etat().joueurActif == 1, "c'est au tour de Bob");
    verifier(partie.etat().tour == 2, "le tour passe à 2");

    verifier(!partie.appliquer(0, magic::Action::finDuTour()).accepte, "Alice ne peut plus terminer le tour");
    verifier(fin.evenements[0].parametres.at("joueurActif") == 1, "paramètre joueurActif : Bob");
    verifier(partie.etat().joueurAttendu == 1, "Bob est attendu");
    verifier(partie.appliquer(1, magic::Action::finDuTour()).accepte, "Bob peut terminer son tour");
}

static void testEngagerDegager() {
    magic::Partie partie(creerDecks(), 1);
    const magic::ObjetId carte = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];

    magic::Resultat engage = partie.appliquer(0, magic::Action::engager(carte));
    verifier(engage.accepte, "engager est accepté");
    verifier(engage.evenements.size() == 1 && engage.evenements[0].regle == "engager", "événement engager");
    verifier(partie.etat().objets[carte].engage, "la carte est engagée");

    magic::Resultat degage = partie.appliquer(0, magic::Action::degager(carte));
    verifier(degage.accepte, "dégager est accepté");
    verifier(!partie.etat().objets[carte].engage, "la carte est dégagée");

    magic::Resultat inconnue = partie.appliquer(0, magic::Action::engager(999));
    verifier(!inconnue.accepte, "une carte inconnue est refusée");
    verifier(inconnue.refus == "Carte inconnue.", "message de refus");
    verifier(engage.evenements[0].parametres.at("engage") == 1, "paramètre engage : 1");
verifier(degage.evenements[0].parametres.at("engage") == 0, "paramètre engage : 0");
}

static void testDeplacer() {
    magic::Partie partie(creerDecks(), 1);
    const magic::Joueur& alice = partie.etat().joueurs[0];
    const magic::ObjetId carte = alice.zone(magic::Zone::Main)[0];

    partie.appliquer(0, magic::Action::engager(carte));
    magic::Resultat deplace = partie.appliquer(0, magic::Action::deplacer(carte, magic::Zone::ChampDeBataille));
    verifier(deplace.accepte, "déplacer est accepté");
    verifier(deplace.evenements.size() == 1 && deplace.evenements[0].regle == "deplacer", "événement déplacer");
    verifier(partie.etat().objets[carte].zone == magic::Zone::ChampDeBataille, "la carte change de zone");
    verifier(!partie.etat().objets[carte].engage, "changer de zone dégage la carte");
    verifier(alice.zone(magic::Zone::Main).size() == 6, "la main perd une carte");
    verifier(alice.zone(magic::Zone::ChampDeBataille).size() == 1, "le champ de bataille gagne une carte");

    magic::Resultat mauvaiseZone = partie.appliquer(0, magic::Action::deplacer(carte, magic::Zone::Nombre));
    verifier(!mauvaiseZone.accepte && mauvaiseZone.refus == "Zone inconnue.", "zone inconnue refusée");

    magic::Resultat inconnue = partie.appliquer(0, magic::Action::deplacer(999, magic::Zone::Main));
    verifier(!inconnue.accepte && inconnue.refus == "Carte inconnue.", "carte inconnue refusée");
    verifier(deplace.evenements[0].parametres.at("arrivee") == static_cast<int>(magic::Zone::ChampDeBataille), "paramètre arrivee : champ de bataille");
}

static void testChangerVie() {
    magic::Partie partie(creerDecks(), 1);

    magic::Resultat resultat = partie.appliquer(0, magic::Action::changerVie(1, -3));
    verifier(resultat.accepte, "changer la vie est accepté");
    verifier(resultat.evenements.size() == 1 && resultat.evenements[0].regle == "changer_vie", "événement changer_vie");
    verifier(partie.etat().joueurs[1].vie == 17, "Bob passe à 17 points de vie");

    magic::Resultat inconnu = partie.appliquer(0, magic::Action::changerVie(5, -1));
    verifier(!inconnu.accepte && inconnu.refus == "Joueur inconnu.", "joueur inconnu refusé");
    verifier(resultat.evenements[0].parametres.at("variation") == -3, "paramètre variation : -3");
}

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


static std::vector<magic::Deck> creerDecksDeTerrains(const std::string& ligneType, const std::string& texteOracle) {
    std::vector<magic::Deck> decks = creerDecks(10, ligneType);
    for (magic::Deck& deck : decks) {
        for (magic::Carte& carte : deck.cartes) carte.texteOracle = texteOracle;
    }
    return decks;
}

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

static void testEngagerTerrainAjouteMana() {
    magic::Partie partie(creerDecksDeTerrains("Basic Land — Plains", "({T}: Add {W}.)"), 1);
    const magic::ObjetId terrain = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];

    magic::Resultat enMain = partie.appliquer(0, magic::Action::engager(terrain));
    verifier(!enMain.accepte && enMain.refus == "Ce terrain n'est pas sur votre champ de bataille.", "pas de mana depuis la main");

    partie.appliquer(0, magic::Action::jouerTerrain(terrain));
    magic::Resultat resultat = partie.appliquer(0, magic::Action::engager(terrain));
    verifier(resultat.accepte, "engager un terrain en jeu est accepté");
    verifier(resultat.evenements.size() == 2 && resultat.evenements[1].regle == "produire_mana", "événement produire_mana");
    verifier(resultat.evenements[1].cause == resultat.evenements[0].id, "le mana est causé par l'engagement");
    verifier(partie.etat().joueurs[0].reserve[static_cast<int>(magic::Mana::Blanc)] == 1, "un mana blanc en réserve");

    magic::Resultat deuxieme = partie.appliquer(0, magic::Action::engager(terrain));
    verifier(!deuxieme.accepte && deuxieme.refus == "Ce terrain est déjà engagé.", "un terrain engagé ne produit pas deux fois");
    verifier(partie.etat().joueurs[0].reserve[static_cast<int>(magic::Mana::Blanc)] == 1, "la réserve n'a pas changé");
}

static void testTerrainDeuxCouleurs() {
    magic::Partie partie(creerDecksDeTerrains("Land", "{T}: Add {B} or {G}."), 1);
    const magic::ObjetId terrain = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];
    partie.appliquer(0, magic::Action::jouerTerrain(terrain));

    magic::Resultat sansChoix = partie.appliquer(0, magic::Action::engager(terrain));
    verifier(!sansChoix.accepte && sansChoix.refus == "Ce terrain produit plusieurs couleurs : choisissez-en une.", "le choix de couleur est obligatoire");
    magic::Resultat impossible = partie.appliquer(0, magic::Action::engager(terrain, magic::Mana::Rouge));
    verifier(!impossible.accepte && impossible.refus == "Ce terrain ne produit pas ce mana.", "couleur non produite refusée");
    verifier(!partie.etat().objets[terrain].engage, "le terrain n'est pas engagé après un refus");

    verifier(partie.appliquer(0, magic::Action::engager(terrain, magic::Mana::Vert)).accepte, "couleur valide acceptée");
    verifier(partie.etat().joueurs[0].reserve[static_cast<int>(magic::Mana::Vert)] == 1, "un mana vert en réserve");
}

static void testReserveVideeAuChangementDePhase() {
    magic::Partie partie(creerDecksDeTerrains("Basic Land — Plains", "({T}: Add {W}.)"), 1);
    const magic::ObjetId terrain = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];
    partie.appliquer(0, magic::Action::jouerTerrain(terrain));
    partie.appliquer(0, magic::Action::engager(terrain));

    magic::Resultat phase = partie.appliquer(0, magic::Action::finDePhase());
    verifier(phase.evenements.size() == 2 && phase.evenements[1].regle == "vider_reserve", "événement vider_reserve");
    verifier(phase.evenements[1].cause == phase.evenements[0].id, "le vidage est causé par la fin de phase");
    verifier(phase.evenements[1].parametres.at("mana") == 1, "un mana perdu");
    verifier(partie.etat().joueurs[0].reserve[static_cast<int>(magic::Mana::Blanc)] == 0, "la réserve est vide");

    magic::Resultat suivante = partie.appliquer(0, magic::Action::finDePhase());
    verifier(suivante.evenements.size() == 1, "réserve déjà vide : pas d'événement de vidage");
}

static void testReserveVideeALaFinDuTour() {
    magic::Partie partie(creerDecksDeTerrains("Basic Land — Plains", "({T}: Add {W}.)"), 1);
    const magic::ObjetId terrain = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];
    partie.appliquer(0, magic::Action::jouerTerrain(terrain));
    partie.appliquer(0, magic::Action::engager(terrain));

    partie.appliquer(0, magic::Action::finDuTour());
    verifier(partie.etat().joueurs[0].reserve[static_cast<int>(magic::Mana::Blanc)] == 0, "la réserve est vidée à la fin du tour");
}

int main() {
    testManaProductible();
    testEngagerTerrainAjouteMana();
    testTerrainDeuxCouleurs();
    testReserveVideeAuChangementDePhase();
    testReserveVideeALaFinDuTour();
    testTerrainHorsPhase();
    testJouerTerrainRefuse();
    testJouerTerrain();
    testMiseEnPlace();
    testPiocherManuelleRefusee();
    testPasSonTour();
    testPiocheAutomatiqueBibliothequeVide();
    testDegagementAuDebutDuTour();
    testFinDuTour();
    testEngagerDegager();
    testDeplacer();
    testChangerVie();
    testTypesDeCartes();
    testTerrainSelonLaPhase();
    testFinDePhase();
    testFinDePhasePasSonTour();
    if (echecs == 0) std::cout << "Tous les tests passent." << std::endl;
    return echecs == 0 ? 0 : 1;
}

