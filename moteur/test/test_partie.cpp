#include "Test.hpp"

#include <stdexcept>

#include "magic/Game.hpp"
#include "magic/ValidateurDeck.hpp"

static magic::Options reglesCompletes() {
    return magic::Options::reglesCompletes();
}

static magic::Partie partieAvecMulligan(unsigned graine, int premier = 0) {
    magic::Options options;
    options.mulligan = true;
    options.premierJoueur = premier;
    return magic::Partie(creerDecks(40), graine, std::make_unique<magic::ArbitreBasique>(), options);
}

static void testPremierJoueurAuHasard() {
    int premiers[2] = {0, 0};
    for (unsigned graine = 1; graine <= 12; ++graine) {
        magic::Partie partie(creerDecks(40), graine, std::make_unique<magic::ArbitreBasique>(), reglesCompletes());
        magic::Partie memeGraine(creerDecks(40), graine, std::make_unique<magic::ArbitreBasique>(), reglesCompletes());
        verifier(partie.etat().joueurActif == memeGraine.etat().joueurActif, "même graine : même premier joueur");
        verifier(partie.journal()[0].regle == "premier_joueur", "événement premier_joueur");
        ++premiers[partie.etat().joueurActif];
    }
    verifier(premiers[0] > 0 && premiers[1] > 0, "sur 12 graines, chacun commence au moins une fois");

    magic::Partie fixe(creerDecks(40), 5);
    verifier(fixe.etat().joueurActif == 0 && fixe.journal()[0].regle == "mise_en_place", "par défaut : Alice commence, sans tirage");
}

static void testGarderLaMain() {
    magic::Partie partie = partieAvecMulligan(1);
    verifier(partie.etat().miseEnPlace.active && partie.etat().joueurAttendu == 0, "la mise en place commence par le premier joueur");
    verifier(partie.etat().joueurs[0].zone(magic::Zone::Main).size() == 7 && partie.etat().joueurs[1].zone(magic::Zone::Main).size() == 7, "7 cartes chacun");
    verifier(partie.appliquer(0, magic::Action::passerPriorite()).regle == "mise_en_place_en_cours", "rien d'autre avant la fin de la mise en place");
    verifier(partie.appliquer(1, magic::Action::garderMain()).regle == "pas_a_vous_de_decider", "Bob attend son tour de décider");

    magic::Resultat garde = partie.appliquer(0, magic::Action::garderMain());
    verifier(garde.accepte && garde.evenements[0].regle == "garder_main" && garde.evenements[0].parametres.at("fond") == 0, "Alice garde sa main de 7 cartes");
    verifier(partie.etat().miseEnPlace.active && partie.etat().joueurAttendu == 1 && partie.etat().miseEnPlace.decideur == 1, "à Bob de décider");
    verifier(partie.appliquer(0, magic::Action::mulligan()).regle == "pas_a_vous_de_decider", "Alice a déjà décidé");

    magic::Resultat fin = partie.appliquer(1, magic::Action::garderMain());
    verifier(fin.accepte && !partie.etat().miseEnPlace.active, "la mise en place est terminée");
    verifier(partie.etat().etape == magic::Etape::Entretien && partie.etat().joueurAttendu == 0 && partie.etat().tour == 1, "le premier tour commence à l'entretien d'Alice");
    verifier(partie.appliquer(0, magic::Action::mulligan()).regle == "pas_de_mise_en_place", "plus de mulligan");
}

static void testMulliganDeLondres() {
    magic::Partie partie = partieAvecMulligan(2);
    const std::vector<magic::ObjetId> avant = partie.etat().joueurs[0].zone(magic::Zone::Main);

    magic::Resultat mulligan = partie.appliquer(0, magic::Action::mulligan());
    verifier(mulligan.accepte && mulligan.evenements[0].regle == "mulligan" && mulligan.evenements[0].parametres.at("nombre") == 1, "un premier mulligan");
    verifier(partie.etat().joueurs[0].zone(magic::Zone::Main).size() == 7 && partie.etat().joueurs[0].zone(magic::Zone::Bibliotheque).size() == 33, "une nouvelle main de 7 cartes");
    verifier(partie.etat().joueurs[0].zone(magic::Zone::Main) != avant, "la main a changé");
    verifier(partie.etat().miseEnPlace.decideur == 0, "Alice décide encore");

    partie.appliquer(0, magic::Action::mulligan());
    verifier(partie.etat().miseEnPlace.mulligans[0] == 2, "deux mulligans");

    magic::Resultat garde = partie.appliquer(0, magic::Action::garderMain());
    verifier(garde.accepte && partie.etat().choix.actif && partie.etat().choix.genre == magic::GenreChoix::Fond, "Alice remet 2 cartes sous sa bibliothèque");
    verifier(partie.etat().choix.min == 2 && partie.etat().choix.max == 2 && partie.etat().joueurAttendu == 0, "exactement 2 cartes");
    verifier(partie.appliquer(0, magic::Action::mulligan()).regle == "choix_en_attente", "le choix d'abord");

    const std::vector<magic::ObjetId> main = partie.etat().joueurs[0].zone(magic::Zone::Main);
    verifier(partie.appliquer(0, magic::Action::choisir({main[0]})).regle == "choix_nombre", "une seule carte ne suffit pas");
    magic::Resultat fond = partie.appliquer(0, magic::Action::choisir({main[0], main[1]}));
    verifier(fond.accepte, "le choix est accepté");
    verifier(partie.etat().joueurs[0].zone(magic::Zone::Main).size() == 5 && partie.etat().joueurs[0].zone(magic::Zone::Bibliotheque).size() == 35, "5 cartes en main, 35 en bibliothèque");
    verifier(partie.etat().joueurs[0].zone(magic::Zone::Bibliotheque).front() == main[1], "les cartes remises sont sous la bibliothèque");
    verifier(partie.etat().miseEnPlace.active && partie.etat().miseEnPlace.decideur == 1, "à Bob de décider");
}

static void testMulliganJusquAuBout() {
    magic::Partie partie = partieAvecMulligan(3);
    for (int i = 0; i < 6; ++i) verifier(partie.appliquer(0, magic::Action::mulligan()).accepte, "mulligan accepté");
    verifier(partie.appliquer(0, magic::Action::mulligan()).regle == "mulligan_impossible", "pas plus de 6 mulligans");
    verifier(partie.appliquer(0, magic::Action::garderMain()).accepte && partie.etat().choix.min == 6, "garder avec 6 cartes à remettre");
}

static void testMulliganDeBob() {
    magic::Partie partie = partieAvecMulligan(4, 1);
    verifier(partie.etat().miseEnPlace.decideur == 1 && partie.etat().joueurActif == 1, "Bob décide le premier quand il commence");
    partie.appliquer(1, magic::Action::mulligan());
    partie.appliquer(1, magic::Action::garderMain());
    partie.appliquer(1, magic::Action::choisir({partie.etat().joueurs[1].zone(magic::Zone::Main)[0]}));
    verifier(partie.etat().miseEnPlace.decideur == 0, "puis Alice");
    partie.appliquer(0, magic::Action::garderMain());
    verifier(!partie.etat().miseEnPlace.active && partie.etat().joueurActif == 1 && partie.etat().joueurAttendu == 1, "le tour 1 est celui de Bob");
}

static void testValidationDesDecks() {
    verifier(magic::validerDeck(creerDecks(40)[0]).empty(), "40 cartes : valide");

    const std::string court = magic::validerDeck(creerDecks(38)[0]);
    verifier(court == "Le deck de Alice compte 38 cartes : il en faut au moins 40.", "deck trop court : " + court);

    magic::Deck etranger = creerDecks(40)[1];
    etranger.cartes[3].codeSet = "xyz";
    etranger.cartes[3].nom = "Carte étrangère";
    verifier(magic::validerDeck(etranger) == "Le deck de Bob contient « Carte étrangère », qui n'est pas une carte de Kaladesh.", "carte hors du set");

    magic::Game jeu(creerDecks(30));
    bool refuse = false;
    std::string explication;
    try {
        jeu.lancer(1);
    } catch (const std::invalid_argument& e) {
        refuse = true;
        explication = e.what();
    }
    verifier(refuse && explication.find("30 cartes") != std::string::npos, "Game refuse un deck invalide avec l'explication : " + explication);
    verifier(!jeu.enCours(), "aucune partie n'est lancée");

    magic::Game valide(creerDecks(40));
    valide.lancer(1);
    verifier(valide.enCours() && valide.etat().miseEnPlace.active, "deux decks valides : la partie démarre avec les règles complètes");
}

// mêmes actions, même graine : même partie, au caractère près
static void testRejeu() {
    for (int fois = 0; fois < 2; ++fois) {
        magic::Game jeu(creerDecks(40));
        jeu.lancer(7, reglesCompletes());
        jeu.appliquer(jeu.etat().joueurAttendu, magic::Action::mulligan());
        jeu.appliquer(jeu.etat().joueurAttendu, magic::Action::garderMain());
        magic::Action fond = magic::Action::choisir({jeu.etat().choix.options[0]});
        jeu.appliquer(jeu.etat().joueurAttendu, fond);
        jeu.appliquer(jeu.etat().joueurAttendu, magic::Action::garderMain());
        for (int i = 0; i < 6; ++i) jeu.appliquer(jeu.etat().joueurAttendu, magic::Action::passerPriorite());
        jeu.appliquer(1 - jeu.etat().joueurAttendu, magic::Action::passerPriorite());

        magic::Game rejeu(creerDecks(40));
        rejeu.reprendre(jeu.sauvegarde());
        verifier(rejeu.journal().size() == jeu.journal().size(), "le journal rejoué a la même taille");
        bool pareil = true;
        for (size_t i = 0; i < jeu.journal().size() && i < rejeu.journal().size(); ++i) {
            if (jeu.journal()[i].texte != rejeu.journal()[i].texte) pareil = false;
        }
        verifier(pareil, "les phrases du journal sont identiques");
        verifier(rejeu.etat().etape == jeu.etat().etape && rejeu.etat().tour == jeu.etat().tour && rejeu.etat().joueurs[0].zone(magic::Zone::Main) == jeu.etat().joueurs[0].zone(magic::Zone::Main),
                 "même étape, même tour, mêmes mains");
    }

    magic::Game autre(creerDecks(40));
    autre.lancer(8, reglesCompletes());
    magic::Game premier(creerDecks(40));
    premier.lancer(7, reglesCompletes());
    verifier(autre.etat().joueurs[0].zone(magic::Zone::Main) != premier.etat().joueurs[0].zone(magic::Zone::Main), "une autre graine donne une autre partie");
}

static void testAvancerJusqua() {
    magic::Game jeu(creerDecks(40));
    jeu.lancer(3, magic::Options());
    magic::Resultat resultat = jeu.avancerJusqua(magic::Etape::Principale1);
    verifier(resultat.accepte && jeu.etat().etape == magic::Etape::Principale1 && jeu.etat().joueurAttendu == 0, "on avance jusqu'à la phase principale 1");
    verifier(resultat.evenements.size() > 4, "les événements des passes sont rendus");

    jeu.avancerJusqua(magic::Etape::Principale1);
    verifier(jeu.etat().etape == magic::Etape::Principale1, "déjà à l'étape : rien ne bouge");

    jeu.modeBac(true);
    jeu.appliquer(0, magic::Action::empiler(jeu.etat().joueurs[0].zone(magic::Zone::Main)[0]));
    jeu.modeBac(false);
    jeu.avancerJusqua(magic::Etape::Fin);
    verifier(jeu.etat().etape == magic::Etape::Principale1, "la pile n'est pas vide : on s'arrête");

    magic::Game mulligan(creerDecks(40));
    mulligan.lancer(3, magic::Options::reglesCompletes());
    mulligan.avancerJusqua(magic::Etape::Principale1);
    verifier(mulligan.etat().miseEnPlace.active, "la mise en place attend les joueurs");
}

static void testResoudrePile() {
    magic::Game jeu(creerDecks(40));
    jeu.lancer(3, magic::Options());
    jeu.modeBac(true);
    jeu.appliquer(0, magic::Action::empiler(jeu.etat().joueurs[0].zone(magic::Zone::Main)[0]));
    jeu.appliquer(0, magic::Action::empiler(jeu.etat().joueurs[0].zone(magic::Zone::Main)[0]));
    jeu.modeBac(false);
    verifier(jeu.etat().pile.size() == 2, "deux éléments sur la pile");

    magic::Resultat resultat = jeu.resoudrePile();
    verifier(resultat.accepte && jeu.etat().pile.size() == 1, "un seul élément se résout");
    verifier(jeu.etat().etape == magic::Etape::Entretien && jeu.etat().joueurAttendu == 0, "l'étape ne change pas, le joueur actif a la priorité");
    jeu.resoudrePile();
    verifier(jeu.etat().pile.empty(), "puis le suivant");
    verifier(jeu.resoudrePile().evenements.empty(), "pile vide : rien ne se passe");
}

int main() {
    testPremierJoueurAuHasard();
    testGarderLaMain();
    testMulliganDeLondres();
    testMulliganJusquAuBout();
    testMulliganDeBob();
    testValidationDesDecks();
    testRejeu();
    testAvancerJusqua();
    testResoudrePile();
    return resumer();
}
