#include "Test.hpp"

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
    verifier(partie.etat().joueurs[1].zone(magic::Zone::Main).size() == 8, "Bob a pioché au début de son tour");
}

static void testFinDePhasePasSonTour() {
    magic::Partie partie(creerDecks(), 1);

    magic::Resultat resultat = partie.appliquer(1, magic::Action::finDePhase());
    verifier(!resultat.accepte && resultat.refus == "Ce n'est pas votre tour.", "Bob ne peut pas terminer la phase d'Alice");
    verifier(resultat.regle == "pas_son_tour", "règle du refus : pas_son_tour");
    verifier(partie.etat().phase == magic::Phase::Principale1, "la phase ne change pas");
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

static void testPiocheAutomatiqueBibliothequeVide() {
    magic::Partie partie(creerDecks(7), 1);
    partie.modeBac(true);

    magic::Resultat fin = partie.appliquer(0, magic::Action::finDuTour());
    verifier(fin.accepte, "la fin du tour est acceptée");
    verifier(fin.evenements.size() == 1, "pas de pioche : la bibliothèque de Bob est vide");
    verifier(partie.etat().joueurs[1].zone(magic::Zone::Main).size() == 7, "la main de Bob ne change pas");
}

static void testDegagementAuDebutDuTour() {
    magic::Partie partie(creerDecks(), 1);
    partie.modeBac(true);
    partie.appliquer(0, magic::Action::finDuTour());
    const magic::ObjetId carte = partie.etat().joueurs[1].zone(magic::Zone::Main)[0];
    partie.appliquer(1, magic::Action::deplacer(carte, magic::Zone::ChampDeBataille));
    partie.appliquer(1, magic::Action::engager(carte));
    verifier(partie.etat().objets[carte].engage, "la carte de Bob est engagée");

    partie.appliquer(1, magic::Action::finDuTour());
    verifier(partie.etat().objets[carte].engage, "elle reste engagée pendant le tour d'Alice");

    magic::Resultat fin = partie.appliquer(0, magic::Action::finDuTour());
    verifier(!partie.etat().objets[carte].engage, "elle est dégagée au début du tour de Bob");
    verifier(fin.evenements.size() == 3 && fin.evenements[1].regle == "degagement", "événement de dégagement");
    verifier(fin.evenements[1].parametres.at("cartes") == 1, "une carte dégagée");
}

static void testFinDuTour() {
    magic::Partie partie(creerDecks(), 1);
    partie.modeBac(true);

    magic::Resultat fin = partie.appliquer(0, magic::Action::finDuTour());
    verifier(fin.accepte, "la fin du tour est acceptée");
    verifier(fin.evenements.size() == 2, "la fin du tour note aussi la pioche automatique de Bob");
    verifier(fin.evenements[0].regle == "fin_du_tour", "premier événement : la fin du tour");
    verifier(fin.evenements[1].regle == "piocher", "deuxième événement : la pioche de Bob");
    verifier(fin.evenements[1].cause == fin.evenements[0].id, "la pioche a pour cause la fin du tour");
    verifier(partie.etat().joueurs[1].zone(magic::Zone::Main).size() == 8, "Bob a pioché : 8 cartes en main");
    verifier(partie.etat().joueurActif == 1, "c'est au tour de Bob");
    verifier(partie.etat().tour == 2, "le tour passe à 2");
    verifier(fin.evenements[0].parametres.at("joueurActif") == 1, "paramètre joueurActif : Bob");
    verifier(partie.etat().joueurAttendu == 1, "Bob est attendu");
}

int main() {
    testMiseEnPlace();
    testFinDePhase();
    testFinDePhasePasSonTour();
    testPiocheAutomatiqueBibliothequeVide();
    testDegagementAuDebutDuTour();
    testFinDuTour();
    return resumer();
}
