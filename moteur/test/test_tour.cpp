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

    magic::Resultat pioche = avancerEtape(partie);
    verifier(partie.etat().etape == magic::Etape::Pioche, "après l'entretien : la pioche");
    verifier(pioche.evenements.size() == 5 && pioche.evenements[2].regle == "fin_d_etape" && pioche.evenements[3].regle == "debut_etape", "fin d'étape puis début d'étape");
    verifier(pioche.evenements[4].regle == "pioche_sautee", "le premier joueur saute sa pioche au premier tour");
    verifier(pioche.evenements[2].cause == pioche.evenements[1].id, "la fin de l'étape a pour cause le dernier passage");
    verifier(pioche.evenements[3].cause == pioche.evenements[2].id, "le début de l'étape a pour cause la fin de la précédente");
    verifier(pioche.evenements[3].parametres.at("etape") == static_cast<int>(magic::Etape::Pioche), "paramètre etape");
    verifier(pioche.evenements[3].texte == "Tour 1 de Alice : étape pioche.", "phrase : " + pioche.evenements[3].texte);

    magic::Resultat principale = avancerEtape(partie);
    verifier(partie.etat().etape == magic::Etape::Principale1, "puis la phase principale 1");
    verifier(principale.evenements.size() == 4 && principale.evenements[3].regle == "debut_etape", "début de la phase principale 1");
    verifier(partie.etat().joueurs[0].zone(magic::Zone::Main).size() == 7, "Alice garde 7 cartes");

    const magic::Etape attendues[] = {
        magic::Etape::DebutCombat, magic::Etape::Attaquants, magic::Etape::FinCombat,
        magic::Etape::Principale2, magic::Etape::Fin,
    };
    for (magic::Etape etape : attendues) {
        avancerEtape(partie);
        verifier(partie.etat().etape == etape, std::string("étape attendue : ") + magic::nomEtape(etape));
    }
    verifier(partie.etat().phase() == magic::Phase::Fin, "l'étape de fin est dans la phase de fin");

    magic::Resultat fin = avancerEtape(partie);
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

    avancerEtape(partie);
    verifier(partie.etat().joueurs[1].zone(magic::Zone::Main).size() == 8, "Bob pioche à l'étape de pioche du tour 2");
    verifier(partie.journal().back().regle == "piocher", "l'événement de pioche est noté");
    verifier(partie.journal().back().cause == partie.journal()[partie.journal().size() - 2].id, "il a pour cause le début de l'étape de pioche");
}

static void testPasLaPriorite() {
    magic::Partie partie(creerDecks(), 1);

    magic::Resultat resultat = partie.appliquer(1, magic::Action::passerPriorite());
    verifier(!resultat.accepte && resultat.refus == "Vous n'avez pas la priorité.", "Bob ne peut pas passer la priorité d'Alice");
    verifier(resultat.regle == "pas_la_priorite", "règle du refus : pas_la_priorite");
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

    magic::Resultat suite = avancerEtape(partie);
    verifier(suite.evenements[4].regle == "vider_reserve", "la réserve se vide au changement d'étape");
    verifier(suite.evenements[4].cause == suite.evenements[3].id, "la cause est le début de l'étape");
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
    magic::Resultat fin = avancerEtape(partie);
    verifier(partie.etat().etape == magic::Etape::Nettoyage && partie.etat().choix.actif, "le nettoyage attend un choix");
    verifier(partie.etat().joueurAttendu == 0 && partie.etat().choix.min == 2 && partie.etat().choix.max == 2, "Alice doit défausser 2 cartes");
    verifier(fin.evenements.back().regle == "choix_defausse", "événement choix_defausse");

    const std::vector<magic::ObjetId> main = partie.etat().joueurs[0].zone(magic::Zone::Main);
    magic::Resultat defausse = partie.appliquer(0, magic::Action::choisir({main[0], main[3]}));
    verifier(defausse.accepte, "la défausse choisie est acceptée");
    verifier(partie.etat().joueurs[0].zone(magic::Zone::Main).size() == 7, "Alice a 7 cartes");
    verifier(partie.etat().objets[main[0]].zone == magic::Zone::Cimetiere && partie.etat().objets[main[3]].zone == magic::Zone::Cimetiere, "les cartes choisies sont au cimetière");
    int defausses = 0;
    for (const magic::Evenement& e : defausse.evenements) {
        if (e.regle == "defausser") ++defausses;
    }
    verifier(defausses == 2, "deux événements defausser");
    verifier(partie.etat().tour == 2 && partie.etat().etape == magic::Etape::Entretien && partie.etat().joueurAttendu == 1, "le tour de Bob commence");
}

static void testPiocheAutomatiqueBibliothequeVide() {
    magic::Partie partie(creerDecks(7), 1);
    allerEn(partie, magic::Etape::Fin);
    avancerEtape(partie);
    avancerEtape(partie);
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

    avancerEtape(partie);
    verifier(espion->debutsDEtape == 3, "et chaque début d'étape suivant");
    verifier(espion->evenements == static_cast<int>(partie.journal().size()), "tous les événements du journal passent par reagir");
}

int main() {
    testDemarrage();
    testMiseEnPlace();
    testTourComplet();
    testPasLaPriorite();
    testReserveVideeAChaqueEtape();
    testDegagementAuDebutDuTour();
    testNettoyageDefausse();
    testPiocheAutomatiqueBibliothequeVide();
    testFinDuTourDebug();
    testArbitreRecoitLesEtapes();
    return resumer();
}
