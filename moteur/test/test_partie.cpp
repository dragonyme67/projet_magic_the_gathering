#include "ReglesREGLES.hh"
#include "actions/Action.hpp"
#include "cartes/Chargement.hpp"
#include "codes/Evenements.hpp"
#include "codes/Zones.hpp"
#include "partie/MiseEnPlace.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static const int refus_de_test = 99;
static int dernierTirage = -1;

// imite une règle : engage objet et note événement, puis refuse si demandé
class Engager : public Action {
public:
    Engager(int objet, bool refuser) : objet_(objet), refuser_(refuser) {}
    void demander(int joueur, REGLES& store) const override {
        store.engage(objet_);
        store.journal.ajouter(evenement_engage, -1, objet_);
        if (refuser_) {
            store.refus(refus_de_test, 3);
        }
    }
private:
    int objet_;
    bool refuser_;
};

class Tirer : public Action {
public:
    explicit Tirer(bool refuser) : refuser_(refuser) {}
    void demander(int joueur, REGLES& store) const override {
        dernierTirage = store.hasard.tirer(1000);
        if (refuser_) {
            store.refus(refus_de_test, 0);
        }
    }
private:
    bool refuser_;
};

static Etat unOurs() {
    Etat etat = etatDeDepart();
    ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    return etat;
}

static void actionAcceptee() {
    Partie partie(unOurs());
    Resultat resultat = partie.appliquer(0, Engager(0, false));
    verifier(resultat.accepte && resultat.refus == refus_aucun, "action acceptée");
    verifier(partie.etat().objets[0].engage, "état relu : ours engagé");
    verifier(partie.journal().evenements.size() == 1 && partie.journal().evenements[0].code == evenement_engage, "événement gardé");
    verifier(resultat.premierEvenement == 0, "premier événement de l'action : 0");
}

static void refusNeChangeRien() {
    Partie partie(unOurs());
    Resultat resultat = partie.appliquer(0, Engager(0, true));
    verifier(!resultat.accepte, "action refusée");
    verifier(resultat.refus == refus_de_test && resultat.valeurDuRefus == 3, "code et valeur du refus");
    verifier(!partie.etat().objets[0].engage, "refus : état inchangé");
    const std::vector<Evenement>& evenements = partie.journal().evenements;
    verifier(evenements.size() == 1, "refus : une seule ligne au journal");
    verifier(evenements[0].code == evenement_refus && evenements[0].a == refus_de_test && evenements[0].b == 3, "ligne evenement_refus avec code et valeur");
}

static void refusNeTirePas() {
    Partie partie(unOurs());
    Partie reference(unOurs());
    partie.appliquer(0, Tirer(true));
    partie.appliquer(0, Tirer(false));
    int apresRefus = dernierTirage;
    reference.appliquer(0, Tirer(false));
    verifier(apresRefus == dernierTirage, "refus : tirage annulé");
}

static void essayerNeChangeRien() {
    Partie partie(unOurs());
    Resultat resultat = partie.essayer(0, Engager(0, false));
    verifier(resultat.accepte, "essai accepté");
    verifier(!partie.etat().objets[0].engage, "essai : état inchangé");
    verifier(partie.journal().evenements.empty(), "essai : journal inchangé");
    resultat = partie.essayer(0, Engager(0, true));
    verifier(!resultat.accepte && resultat.refus == refus_de_test, "essai refusé : même réponse que vrai coup");
    verifier(partie.journal().evenements.empty(), "essai refusé : journal inchangé");
}

static void essayerNeTirePas() {
    Partie partie(unOurs());
    Partie reference(unOurs());
    partie.essayer(0, Tirer(false));
    int essai = dernierTirage;
    partie.essayer(0, Tirer(false));
    partie.essayer(0, Tirer(false));
    partie.appliquer(0, Tirer(false));
    int vraiCoup = dernierTirage;
    reference.appliquer(0, Tirer(false));
    verifier(vraiCoup == dernierTirage, "essais : hasard de partie inchangé");
    verifier(essai == vraiCoup, "essai tire comme vrai coup");
}

static std::vector<Deck> deuxDecks() {
    return {chargerDeck("data/database.sqlite", "resources", "deck_1", "Alice"),
            chargerDeck("data/database.sqlite", "resources", "deck_2", "Bob")};
}

static void unObjetParCarte() {
    Hasard hasard(42);
    Etat etat = miseEnPlace(deuxDecks(), hasard);
    verifier(etat.joueurs.size() == 2 && etat.joueurs[0].nom == "Alice" && etat.joueurs[1].nom == "Bob", "joueurs nommés");
    verifier(etat.objets.size() == 80, "un objet par carte des decks");
    for (int joueur = 0; joueur < 2; joueur++) {
        std::vector<int> bibliotheque = etat.dans(joueur, zone_bibliotheque);
        verifier(bibliotheque.size() == 40, "40 cartes en bibliothèque");
        for (int position = 0; position < 40; position++) {
            const Objet& objet = etat.objets[bibliotheque[position]];
            verifier(objet.position == position && objet.proprietaire == joueur, "positions 0 à 39, propriétaire");
        }
    }
}

static void memeGraineMemesBibliotheques() {
    Partie premiere(deuxDecks(), 42);
    Partie seconde(deuxDecks(), 42);
    Partie autre(deuxDecks(), 43);
    for (int joueur = 0; joueur < 2; joueur++) {
        std::vector<int> bibliotheque = premiere.etat().dans(joueur, zone_bibliotheque);
        verifier(bibliotheque == seconde.etat().dans(joueur, zone_bibliotheque), "même graine, même bibliothèque");
        verifier(premiere.etat().dans(joueur, zone_main) == seconde.etat().dans(joueur, zone_main), "même graine, même main");
        verifier(bibliotheque != autre.etat().dans(joueur, zone_bibliotheque), "autre graine, autre bibliothèque");
    }
}

int main() {
    actionAcceptee();
    refusNeChangeRien();
    refusNeTirePas();
    essayerNeChangeRien();
    essayerNeTirePas();
    unObjetParCarte();
    memeGraineMemesBibliotheques();
    return 0;
}
