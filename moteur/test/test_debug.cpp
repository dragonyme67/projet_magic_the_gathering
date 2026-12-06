#include "Test.hpp"

static void testActionsDebugRefuseesHorsBac() {
    magic::Partie partie(creerDecks(), 1);
    const magic::ObjetId carte = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];

    verifier(partie.appliquer(0, magic::Action::piocher()).regle == "action_debug", "piocher est refusé hors bac");
    verifier(partie.appliquer(0, magic::Action::deplacer(carte, magic::Zone::Cimetiere)).regle == "action_debug", "deplacer est refusé hors bac");
    verifier(partie.appliquer(0, magic::Action::engager(carte)).regle == "action_debug", "engager est refusé hors bac");
    verifier(partie.appliquer(0, magic::Action::degager(carte)).regle == "action_debug", "degager est refusé hors bac");
    verifier(partie.appliquer(0, magic::Action::changerVie(1, -3)).regle == "action_debug", "changerVie est refusé hors bac");
    verifier(partie.appliquer(0, magic::Action::finDuTour()).regle == "action_debug", "finDuTour est refusé hors bac");
    verifier(partie.etat().joueurs[0].zone(magic::Zone::Main).size() == 7, "rien n'a changé");
    verifier(partie.etat().joueurs[1].vie == 20, "la vie de Bob n'a pas changé");
    verifier(partie.etat().tour == 1, "le tour n'a pas changé");

    partie.modeBac(true);
    verifier(partie.appliquer(0, magic::Action::piocher()).accepte, "piocher est permis en bac");
    partie.modeBac(false);
    verifier(!partie.appliquer(0, magic::Action::piocher()).accepte, "le bac se referme");
}

static void testPiocherBac() {
    magic::Partie partie(creerDecks(), 1);
    partie.modeBac(true);

    magic::Resultat resultat = partie.appliquer(1, magic::Action::piocher());
    verifier(resultat.accepte, "Bob pioche en bac pendant le tour d'Alice");
    verifier(partie.etat().joueurs[1].zone(magic::Zone::Main).size() == 8, "la main de Bob compte 8 cartes");

    partie.appliquer(0, magic::Action::piocher());
    partie.appliquer(0, magic::Action::piocher());
    partie.appliquer(0, magic::Action::piocher());
    magic::Resultat vide = partie.appliquer(0, magic::Action::piocher());
    verifier(vide.accepte && vide.evenements[0].regle == "pioche_vide", "piocher dans une bibliothèque vide est noté");
    verifier(partie.etat().partieTerminee && partie.etat().vainqueur == 1, "Alice perd la partie : Bob gagne");
}

static void testEngagerDegager() {
    magic::Partie partie(creerDecks(), 1);
    partie.modeBac(true);
    const magic::ObjetId carte = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];

    magic::Resultat engage = partie.appliquer(0, magic::Action::engager(carte));
    verifier(engage.accepte, "engager est accepté");
    verifier(engage.evenements.size() == 1 && engage.evenements[0].regle == "engager", "événement engager");
    verifier(partie.etat().objets[carte].engage, "la carte est engagée");
    verifier(engage.evenements[0].parametres.at("engage") == 1, "paramètre engage : 1");

    magic::Resultat degage = partie.appliquer(0, magic::Action::degager(carte));
    verifier(degage.accepte, "dégager est accepté");
    verifier(!partie.etat().objets[carte].engage, "la carte est dégagée");
    verifier(degage.evenements[0].parametres.at("engage") == 0, "paramètre engage : 0");

    magic::Resultat inconnue = partie.appliquer(0, magic::Action::engager(999));
    verifier(!inconnue.accepte && inconnue.refus == "Carte inconnue.", "une carte inconnue est refusée");
}

static void testDeplacer() {
    magic::Partie partie(creerDecks(), 1);
    partie.modeBac(true);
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
    verifier(deplace.evenements[0].parametres.at("arrivee") == static_cast<int>(magic::Zone::ChampDeBataille), "paramètre arrivee : champ de bataille");

    magic::Resultat mauvaiseZone = partie.appliquer(0, magic::Action::deplacer(carte, magic::Zone::Nombre));
    verifier(!mauvaiseZone.accepte && mauvaiseZone.refus == "Zone inconnue.", "zone inconnue refusée");

    magic::Resultat inconnue = partie.appliquer(0, magic::Action::deplacer(999, magic::Zone::Main));
    verifier(!inconnue.accepte && inconnue.refus == "Carte inconnue.", "carte inconnue refusée");
}

static void testChangerVie() {
    magic::Partie partie(creerDecks(), 1);
    partie.modeBac(true);

    magic::Resultat resultat = partie.appliquer(0, magic::Action::changerVie(1, -3));
    verifier(resultat.accepte, "changer la vie est accepté");
    verifier(resultat.evenements.size() == 1 && resultat.evenements[0].regle == "changer_vie", "événement changer_vie");
    verifier(partie.etat().joueurs[1].vie == 17, "Bob passe à 17 points de vie");
    verifier(resultat.evenements[0].parametres.at("variation") == -3, "paramètre variation : -3");

    magic::Resultat inconnu = partie.appliquer(0, magic::Action::changerVie(5, -1));
    verifier(!inconnu.accepte && inconnu.refus == "Joueur inconnu.", "joueur inconnu refusé");
}

int main() {
    testActionsDebugRefuseesHorsBac();
    testPiocherBac();
    testEngagerDegager();
    testDeplacer();
    testChangerVie();
    return resumer();
}
