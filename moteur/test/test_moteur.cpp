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


static std::vector<magic::Deck> creerDecks(int cartesParDeck = 10) {
    std::vector<magic::Deck> decks(2);
    decks[0].joueur = "Alice";
    decks[1].joueur = "Bob";
    for (int i = 0; i < cartesParDeck; ++i) {
        magic::Carte carte;
        carte.nom = "Carte" + std::to_string(i);
        decks[0].cartes.push_back(carte);
        decks[1].cartes.push_back(carte);
    }
    return decks;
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

static void testPiocherAccepte() {
    magic::Partie partie(creerDecks(), 1);
    const magic::Joueur& alice = partie.etat().joueurs[0];

    magic::Resultat resultat = partie.appliquer(0, magic::Action::piocher());
    verifier(resultat.accepte, "la pioche est acceptée");
    verifier(resultat.refus.empty(), "pas de refus");
    verifier(resultat.evenements.size() == 1, "un événement");
    verifier(resultat.evenements[0].regle == "piocher", "règle de l'événement");
    verifier(alice.zone(magic::Zone::Main).size() == 8, "la main passe à 8 cartes");
    verifier(alice.zone(magic::Zone::Bibliotheque).size() == 2, "la bibliothèque passe à 2 cartes");
    verifier(resultat.evenements[0].parametres.at("objet") == alice.zone(magic::Zone::Main).back(), "paramètre objet : la carte piochée");
}

static void testPiocherDeuxFois() {
    magic::Partie partie(creerDecks(), 1);
    const magic::Joueur& alice = partie.etat().joueurs[0];

    magic::Resultat premier = partie.appliquer(0, magic::Action::piocher());
    verifier(premier.accepte, "la première pioche est acceptée");
    verifier(alice.zone(magic::Zone::Main).size() == 8, "la main passe à 8 cartes");

    magic::Resultat second = partie.appliquer(0, magic::Action::piocher());
    verifier(!second.accepte, "la seconde pioche du même tour est refusée");
    verifier(second.refus == "Vous avez déjà pioché ce tour-ci.", "message de refus");
    verifier(alice.zone(magic::Zone::Main).size() == 8, "la main ne change pas");
}

static void testPasSonTour() {
    magic::Partie partie(creerDecks(), 1);
    const magic::Joueur& bob = partie.etat().joueurs[1];

    magic::Resultat resultat = partie.appliquer(1, magic::Action::piocher());
    verifier(!resultat.accepte, "Bob ne peut pas piocher pendant le tour d'Alice");
    verifier(resultat.refus == "Ce n'est pas votre tour.", "message de refus");
    verifier(bob.zone(magic::Zone::Main).size() == 7, "la main de Bob ne change pas");
}

static void testBibliothequeVide() {
    magic::Partie partie(creerDecks(7), 1);

    magic::Resultat resultat = partie.appliquer(0, magic::Action::piocher());
    verifier(!resultat.accepte, "on ne pioche pas dans une bibliothèque vide");
    verifier(resultat.refus == "La bibliothèque est vide.", "message de refus");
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

    verifier(!partie.appliquer(0, magic::Action::piocher()).accepte, "Alice ne peut plus piocher");
    verifier(partie.appliquer(1, magic::Action::piocher()).accepte, "Bob peut piocher");
    verifier(fin.evenements[0].parametres.at("joueurActif") == 1, "paramètre joueurActif : Bob");
    verifier(partie.etat().joueurAttendu == 1, "Bob est attendu");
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

int main() {
    testMiseEnPlace();
    testPiocherAccepte();
    testPiocherDeuxFois();
    testPasSonTour();
    testBibliothequeVide();
    testDegagementAuDebutDuTour();
    testFinDuTour();
    testEngagerDegager();
    testDeplacer();
    testChangerVie();
    if (echecs == 0) std::cout << "Tous les tests passent." << std::endl;
    return echecs == 0 ? 0 : 1;
}
