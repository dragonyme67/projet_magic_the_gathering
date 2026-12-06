#include "Test.hpp"

// compte les événements que l'arbitre reçoit
class ArbitreEspion : public magic::ArbitreBasique {
public:
    void reagir(const magic::Etat&, const magic::Evenement& evenement, magic::Effets&) override {
        if (evenement.regle == "debut_etape") ++debutsDEtape;
        ++evenements;
    }
    int debutsDEtape = 0;
    int evenements = 0;
};

static void testDemarrage() {
    magic::Partie partie(creerDecks(), 1);

    verifier(partie.etat().etape == magic::Etape::Entretien, "la partie démarre à l'entretien du premier joueur");
    verifier(partie.etat().tour == 1 && partie.etat().joueurActif == 0 && partie.etat().joueurAttendu == 0, "tour 1, Alice");
    verifier(partie.journal().size() == 4, "mise en place x2, début du dégagement, début de l'entretien");
    verifier(partie.journal()[2].regle == "debut_etape" && partie.journal()[3].regle == "debut_etape", "les étapes sont notées");
    verifier(partie.journal()[3].cause == partie.journal()[2].id, "l'entretien suit le dégagement");
}

static void testTourComplet() {
    magic::Partie partie(creerDecks(), 1);

    magic::Resultat pioche = partie.appliquer(0, magic::Action::finDePhase());
    verifier(partie.etat().etape == magic::Etape::Pioche, "après l'entretien : la pioche");
    verifier(pioche.evenements.size() == 3 && pioche.evenements[0].regle == "fin_d_etape" && pioche.evenements[1].regle == "debut_etape", "fin d'étape puis début d'étape");
    verifier(pioche.evenements[2].regle == "pioche_sautee", "le premier joueur saute sa pioche au premier tour");
    verifier(pioche.evenements[1].cause == pioche.evenements[0].id, "le début de l'étape a pour cause la fin de la précédente");
    verifier(pioche.evenements[1].parametres.at("etape") == static_cast<int>(magic::Etape::Pioche), "paramètre etape");
    verifier(pioche.evenements[1].texte == "Tour 1 de Alice : étape pioche.", "phrase : " + pioche.evenements[1].texte);

    magic::Resultat principale = partie.appliquer(0, magic::Action::finDePhase());
    verifier(partie.etat().etape == magic::Etape::Principale1, "puis la phase principale 1");
    verifier(principale.evenements.size() == 2 && principale.evenements[1].regle == "debut_etape", "début de la phase principale 1");
    verifier(partie.etat().joueurs[0].zone(magic::Zone::Main).size() == 7, "Alice garde 7 cartes");

    const magic::Etape attendues[] = {
        magic::Etape::DebutCombat, magic::Etape::Attaquants, magic::Etape::FinCombat,
        magic::Etape::Principale2, magic::Etape::Fin,
    };
    for (magic::Etape etape : attendues) {
        partie.appliquer(0, magic::Action::finDePhase());
        verifier(partie.etat().etape == etape, std::string("étape attendue : ") + magic::nomEtape(etape));
    }
    verifier(partie.etat().phase() == magic::Phase::Fin, "l'étape de fin est dans la phase de fin");

    magic::Resultat fin = partie.appliquer(0, magic::Action::finDePhase());
    verifier(fin.accepte, "terminer l'étape de fin est accepté");
    verifier(partie.etat().tour == 2 && partie.etat().joueurActif == 1 && partie.etat().joueurAttendu == 1, "le tour de Bob commence");
    verifier(partie.etat().etape == magic::Etape::Entretien, "Bob attend à l'entretien");
    bool nettoyage = false;
    bool finDuTour = false;
    bool degagement = false;
    for (const magic::Evenement& e : fin.evenements) {
        if (e.regle == "debut_etape" && e.parametres.at("etape") == static_cast<int>(magic::Etape::Nettoyage)) nettoyage = true;
        if (e.regle == "fin_du_tour") finDuTour = true;
        if (e.regle == "debut_etape" && e.parametres.at("etape") == static_cast<int>(magic::Etape::Degagement)) degagement = true;
    }
    verifier(nettoyage && finDuTour && degagement, "nettoyage, fin du tour et dégagement s'enchaînent sans priorité");

    partie.appliquer(1, magic::Action::finDePhase());
    verifier(partie.etat().joueurs[1].zone(magic::Zone::Main).size() == 8, "Bob pioche à l'étape de pioche du tour 2");
    verifier(partie.journal().back().regle == "piocher", "l'événement de pioche est noté");
    verifier(partie.journal().back().cause == partie.journal()[partie.journal().size() - 2].id, "il a pour cause le début de l'étape de pioche");
}

static void testFinDePhasePasSonTour() {
    magic::Partie partie(creerDecks(), 1);

    magic::Resultat resultat = partie.appliquer(1, magic::Action::finDePhase());
    verifier(!resultat.accepte && resultat.refus == "Ce n'est pas votre tour.", "Bob ne peut pas terminer l'étape d'Alice");
    verifier(resultat.regle == "pas_son_tour", "règle du refus : pas_son_tour");
    verifier(partie.etat().etape == magic::Etape::Entretien, "l'étape ne change pas");
}

static void testMiseEnPlace() {
    magic::Partie partie(creerDecks(), 1);

    for (int joueur = 0; joueur < 2; ++joueur) {
        const magic::Joueur& j = partie.etat().joueurs[joueur];
        verifier(j.zone(magic::Zone::Main).size() == 7, "la main de départ compte 7 cartes");
        verifier(j.zone(magic::Zone::Bibliotheque).size() == 3, "il reste 3 cartes dans la bibliothèque");
    }
    verifier(partie.journal()[0].regle == "mise_en_place", "règle de l'événement de mise en place");
    verifier(partie.journal()[0].parametres.at("cartes") == 7, "paramètre cartes : 7 cartes piochées");
}

static void testReserveVideeAChaqueEtape() {
    magic::Partie partie(creerDecksDeTerrains("Basic Land — Plains", "({T}: Add {W}.)"), 1);
    allerEn(partie, magic::Etape::Principale1);
    const magic::ObjetId terrain = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];
    partie.appliquer(0, magic::Action::jouerTerrain(terrain));
    partie.appliquer(0, magic::Action::activerCapaciteMana(terrain));

    magic::Resultat suite = partie.appliquer(0, magic::Action::finDePhase());
    verifier(suite.evenements.size() == 3 && suite.evenements[2].regle == "vider_reserve", "la réserve se vide au changement d'étape");
    verifier(suite.evenements[2].cause == suite.evenements[1].id, "la cause est le début de l'étape");
    verifier(partie.etat().joueurs[0].reserve[static_cast<int>(magic::Mana::Blanc)] == 0, "réserve vide");
}

static void testDegagementAuDebutDuTour() {
    magic::Partie partie(creerDecks(), 1);
    partie.modeBac(true);
    partie.appliquer(0, magic::Action::finDuTour());
    const magic::ObjetId carte = partie.etat().joueurs[1].zone(magic::Zone::Main)[0];
    partie.appliquer(1, magic::Action::deplacer(carte, magic::Zone::ChampDeBataille));
    partie.appliquer(1, magic::Action::engager(carte));

    partie.appliquer(1, magic::Action::finDuTour());
    verifier(partie.etat().objets[carte].engage, "elle reste engagée pendant le tour d'Alice");

    magic::Resultat fin = partie.appliquer(0, magic::Action::finDuTour());
    verifier(!partie.etat().objets[carte].engage, "elle est dégagée au début du tour de Bob");
    bool trouve = false;
    for (const magic::Evenement& e : fin.evenements) {
        if (e.regle == "degagement" && e.parametres.at("cartes") == 1) trouve = true;
    }
    verifier(trouve, "événement de dégagement : une carte");
}

static void testNettoyageDefausse() {
    magic::Partie partie(creerDecks(), 1);
    partie.modeBac(true);
    partie.appliquer(0, magic::Action::piocher());
    partie.appliquer(0, magic::Action::piocher());
    partie.modeBac(false);
    verifier(partie.etat().joueurs[0].zone(magic::Zone::Main).size() == 9, "Alice a 9 cartes");

    allerEn(partie, magic::Etape::Fin);
    magic::Resultat fin = partie.appliquer(0, magic::Action::finDePhase());
    verifier(partie.etat().joueurs[0].zone(magic::Zone::Main).size() == 7, "Alice défausse jusqu'à 7 cartes");
    verifier(partie.etat().joueurs[0].zone(magic::Zone::Cimetiere).size() == 2, "deux cartes au cimetière");
    int defausses = 0;
    for (const magic::Evenement& e : fin.evenements) {
        if (e.regle == "defausser") ++defausses;
    }
    verifier(defausses == 2, "deux événements defausser");
}

static void testPiocheAutomatiqueBibliothequeVide() {
    magic::Partie partie(creerDecks(7), 1);
    allerEn(partie, magic::Etape::Fin);
    partie.appliquer(0, magic::Action::finDePhase());
    partie.appliquer(1, magic::Action::finDePhase());
    verifier(partie.etat().etape == magic::Etape::Pioche, "Bob est à l'étape de pioche");
    verifier(partie.etat().joueurs[1].zone(magic::Zone::Main).size() == 7, "bibliothèque vide : la main de Bob ne change pas");
}

static void testFinDuTourDebug() {
    magic::Partie partie(creerDecks(), 1);
    partie.modeBac(true);

    magic::Resultat fin = partie.appliquer(0, magic::Action::finDuTour());
    verifier(fin.accepte, "la fin du tour est acceptée en bac");
    verifier(partie.etat().joueurActif == 1 && partie.etat().tour == 2, "c'est au tour de Bob");
    verifier(partie.etat().etape == magic::Etape::Entretien, "Bob est à l'entretien");
    verifier(partie.etat().joueurAttendu == 1, "Bob est attendu");
}

static void testArbitreRecoitLesEtapes() {
    ArbitreEspion* espion = new ArbitreEspion();
    magic::Partie partie(creerDecks(), 1, std::unique_ptr<magic::Arbitre>(espion));
    verifier(espion->debutsDEtape == 2, "l'arbitre reçoit les débuts d'étape du démarrage");

    partie.appliquer(0, magic::Action::finDePhase());
    verifier(espion->debutsDEtape == 3, "et chaque début d'étape suivant");
    verifier(espion->evenements == static_cast<int>(partie.journal().size()), "tous les événements du journal passent par reagir");
}

int main() {
    testDemarrage();
    testMiseEnPlace();
    testTourComplet();
    testFinDePhasePasSonTour();
    testReserveVideeAChaqueEtape();
    testDegagementAuDebutDuTour();
    testNettoyageDefausse();
    testPiocheAutomatiqueBibliothequeVide();
    testFinDuTourDebug();
    testArbitreRecoitLesEtapes();
    return resumer();
}
