#include "ReglesREGLES.hh"
#include "actions/Choisir.hpp"
#include "actions/DeclarerAttaquants.hpp"
#include "actions/PasserPriorite.hpp"
#include "cartes/Chargement.hpp"
#include "codes/Etapes.hpp"
#include "codes/Evenements.hpp"
#include "codes/GenresDeChoix.hpp"
#include "codes/Zones.hpp"
#include "partie/MiseEnPlace.hpp"
#include "partie/Partie.hpp"
#include "store/Projection.hpp"
#include "test/Test.hpp"

static std::vector<Deck> deuxDecks() {
    return {chargerDeck("data/database.sqlite", "resources", "deck_1", "Alice"),
            chargerDeck("data/database.sqlite", "resources", "deck_2", "Bob")};
}

// sans attaquer
static void passerJusqua(Partie& partie, int tour, int etape) {
    for (int passes = 0; passes < 200 && !(partie.etat().tour == tour && partie.etat().etape == etape); passes++) {
        if (partie.etat().decisionAttendue == decision_attaquants) {
            partie.appliquer(partie.etat().joueurAttendu, DeclarerAttaquants({}));
        } else {
            partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
        }
    }
    verifier(partie.etat().tour == tour && partie.etat().etape == etape, "étape atteinte en passant");
}

static void passerDeuxFois(Partie& partie) {
    partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
    partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
}

// tour 1, joueur 0 actif, étape de fin, priorité au joueur 0
static Etat finDuTour1() {
    Etat etat = etatDeDepart();
    etat.etape = etape_fin;
    return etat;
}

// tour 2, joueur 1 actif, entretien, priorité au joueur 1
static Etat entretienDuTour2() {
    Etat etat = etatDeDepart();
    etat.tour = 2;
    etat.joueurActif = 1;
    etat.joueurAttendu = 1;
    etat.etape = etape_entretien;
    return etat;
}

static void debutDePartie() {
    std::vector<Deck> decks = deuxDecks();
    Hasard hasard(42);
    Etat melange = miseEnPlace(decks, hasard);
    Partie partie(decks, 42);
    const Etat& etat = partie.etat();
    verifier(etat.tour == 1 && etat.joueurActif == 0, "tour 1, joueur 0 actif");
    verifier(etat.etape == etape_entretien && etat.joueurAttendu == 0 && etat.decisionAttendue == decision_priorite,
             "dégagement sans priorité, puis entretien avec priorité au joueur 0");
    for (int joueur = 0; joueur < 2; joueur++) {
        std::vector<int> bibliotheque = melange.dans(joueur, zone_bibliotheque);
        std::vector<int> septDuDessus;
        for (int rang = 0; rang < 7; rang++) {
            septDuDessus.push_back(bibliotheque[rang]);
        }
        std::vector<int> main = etat.dans(joueur, zone_main);
        verifier(main == septDuDessus, "main de départ : sept cartes du dessus, dans l'ordre");
        for (int rang = 0; rang < 7; rang++) {
            verifier(etat.objets[main[rang]].position == rang, "main : positions 0 à 6");
        }
        verifier(etat.dans(joueur, zone_bibliotheque).size() == 33, "33 cartes en bibliothèque");
    }
}

static void premierJoueurNePiochePasAuTour1() {
    Partie partie(deuxDecks(), 42);
    passerJusqua(partie, 1, etape_principale_1);
    verifier(partie.etat().dans(0, zone_main).size() == 7, "joueur 0 ne pioche pas au tour 1");
}

static void secondJoueurPiocheAuTour2() {
    Partie partie(deuxDecks(), 42);
    passerJusqua(partie, 2, etape_principale_1);
    verifier(partie.etat().dans(1, zone_main).size() == 8, "joueur 1 pioche au tour 2");
    verifier(partie.etat().dans(0, zone_main).size() == 7, "joueur 0 ne pioche pas au tour de l'autre");
}

static void tourCompletDonneLaMainAuJoueurSuivant() {
    Partie partie(deuxDecks(), 42);
    passerJusqua(partie, 1, etape_fin);
    passerDeuxFois(partie);
    const Etat& etat = partie.etat();
    verifier(etat.tour == 2 && etat.joueurActif == 1, "tour 2 au joueur 1");
    verifier(etat.etape == etape_entretien && etat.joueurAttendu == 1, "ni nettoyage ni dégagement avec priorité : entretien du joueur 1");
}

static void degagementDuJoueurActif() {
    Etat etat = finDuTour1();
    int chezAlice = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    int chezBob = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    etat.objets[chezAlice].engage = true;
    etat.objets[chezBob].engage = true;
    Partie partie(etat);
    passerDeuxFois(partie);
    verifier(!partie.etat().objets[chezBob].engage, "permanent du joueur actif dégagé");
    verifier(partie.etat().objets[chezAlice].engage, "permanent de l'autre joueur toujours engagé");
}

static void malDInvocationFinitAuTourSuivant() {
    Etat etat = finDuTour1();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    etat.objets[ours].arriveAuTour = 1;
    Journal journal;
    Hasard hasard(1);
    Relecture relecture(etat);
    chr::Shared_obj<REGLES> store = REGLES::create(journal, hasard, relecture);
    projeter(etat, *store);
    store->demande_passer(0);
    store->demande_passer(1);
    store->relire();
    verifier(relecture.etat().tour == 2, "tour 2 atteint");
    verifier(!relecture.caracteristiques()[ours].malDInvocation, "tour suivant : plus de mal d'invocation");
}

static void piocheLaCarteDuDessus() {
    Etat etat = entretienDuTour2();
    std::shared_ptr<const Carte> carte = fabriquerCreature(1, 1, {});
    int enMain = ajouterObjet(etat, carte, 1, zone_main);
    int enMainAvant = ajouterObjet(etat, carte, 1, zone_main);
    int enMainMilieu = ajouterObjet(etat, carte, 1, zone_main);
    int milieu = ajouterObjet(etat, carte, 1, zone_bibliotheque);
    int dessus = ajouterObjet(etat, carte, 1, zone_bibliotheque);
    int fond = ajouterObjet(etat, carte, 1, zone_bibliotheque);
    etat.objets[enMain].position = 4;
    etat.objets[enMainAvant].position = 1;
    etat.objets[enMainMilieu].position = 2;
    etat.objets[milieu].position = 5;
    etat.objets[dessus].position = 3;
    etat.objets[fond].position = 9;
    Partie partie(etat);
    passerDeuxFois(partie);
    verifier(partie.etat().etape == etape_pioche, "étape de pioche");
    verifier(partie.etat().objets[dessus].zone == zone_main, "plus petite position piochée");
    verifier(partie.etat().objets[dessus].position == 5, "placée après plus grande position de main");
    verifier(partie.etat().dans(1, zone_bibliotheque) == std::vector<int>{milieu, fond}, "reste de bibliothèque");
    const Evenement& pioche = partie.journal().evenements.back();
    verifier(pioche.code == evenement_pioche && pioche.a == 1 && pioche.b == dessus, "pioche notée au journal");
}

static void piocheDansBibliothequeVide() {
    Partie partie(entretienDuTour2());
    passerDeuxFois(partie);
    verifier(partie.etat().joueurs[1].aPiocheDansUneBibliothequeVide, "joueur actif a pioché dans le vide");
    verifier(!partie.etat().joueurs[0].aPiocheDansUneBibliothequeVide, "autre joueur non");
    bool notee = false;
    for (const Evenement& evenement : partie.journal().evenements) {
        notee = notee || (evenement.code == evenement_pioche_dans_le_vide && evenement.a == 1);
    }
    verifier(notee, "pioche dans le vide notée");
}

static void sansInitiativePasDEtapeDeDegatsDInitiative() {
    Etat etat = etatDeDepart();
    etat.etape = etape_bloqueurs;
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    etat.combat = {Attaque{ours, 1}};
    Partie partie(etat);
    passerDeuxFois(partie);
    verifier(partie.etat().etape == etape_degats, "bloqueurs puis dégâts, sans étape d'initiative");
}

// 514.1 : 9 cartes au nettoyage : défausse de 2 avant 514.2, puis tour suivant
static void mainLimiteeASeptAuNettoyage() {
    Etat etat = finDuTour1();
    std::vector<int> main;
    for (int i = 0; i < 9; i++) {
        main.push_back(ajouterObjet(etat, fabriquerTerrain(), 0, zone_main));
    }
    int blesse = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    etat.objets[blesse].degatsMarques = 1;
    Partie partie(etat);
    passerDeuxFois(partie);
    const ChoixEnAttente& choix = partie.etat().choix;
    verifier(partie.etat().etape == etape_nettoyage && partie.etat().decisionAttendue == decision_choix && choix.joueur == 0, "question au nettoyage");
    verifier(choix.genre == choix_defausse && choix.min == 2 && choix.max == 2 && choix.options.size() == 9, "défausser 2 cartes parmi 9");
    verifier(partie.etat().objets[blesse].degatsMarques == 1, "dégâts encore là pendant la question");
    verifier(!partie.appliquer(0, Choisir({main[0]})).accepte, "une seule carte : refusé");
    verifier(partie.appliquer(0, Choisir({main[0], main[1]})).accepte, "deux cartes : accepté");
    const Etat& apres = partie.etat();
    verifier(apres.dans(0, zone_main).size() == 7 && apres.dans(0, zone_cimetiere).size() == 2, "7 en main, 2 au cimetière");
    verifier(apres.objets[blesse].degatsMarques == 0, "dégâts retirés après la défausse");
    verifier(apres.tour == 2 && apres.joueurActif == 1 && apres.etape == etape_entretien && apres.joueurAttendu == 1, "tour suivant");
    verifier(apres.choix.joueur == -1 && apres.passesDePriorite == 0, "plus de question, passes à 0");
}

// 7 cartes au joueur actif, 9 à l'adversaire : aucune question
static void septCartesSansQuestion() {
    Etat etat = finDuTour1();
    for (int i = 0; i < 7; i++) {
        ajouterObjet(etat, fabriquerTerrain(), 0, zone_main);
    }
    for (int i = 0; i < 9; i++) {
        ajouterObjet(etat, fabriquerTerrain(), 1, zone_main);
    }
    Partie partie(etat);
    passerDeuxFois(partie);
    verifier(partie.etat().tour == 2 && partie.etat().etape == etape_entretien && partie.etat().choix.joueur == -1, "pas de question");
    verifier(partie.etat().dans(0, zone_main).size() == 7 && partie.etat().dans(1, zone_main).size() == 9, "mains intactes");
}

int main() {
    debutDePartie();
    premierJoueurNePiochePasAuTour1();
    secondJoueurPiocheAuTour2();
    tourCompletDonneLaMainAuJoueurSuivant();
    degagementDuJoueurActif();
    malDInvocationFinitAuTourSuivant();
    piocheLaCarteDuDessus();
    piocheDansBibliothequeVide();
    sansInitiativePasDEtapeDeDegatsDInitiative();
    mainLimiteeASeptAuNettoyage();
    septCartesSansQuestion();
    return 0;
}
