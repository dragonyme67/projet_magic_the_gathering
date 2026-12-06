#include "Test.hpp"

// 5 terrains et 5 éphémères pour Alice, 10 créatures pour Bob
static std::vector<magic::Deck> decksPourLaPile() {
    std::vector<magic::Deck> decks = creerDecks(10, "Creature — Bear");
    for (int i = 0; i < 10; ++i) {
        decks[0].cartes[i].ligneType = i < 5 ? "Basic Land — Plains" : "Instant";
        decks[1].cartes[i].force = "2";
        decks[1].cartes[i].endurance = "2";
    }
    return decks;
}

static magic::ObjetId carteEnMain(const magic::Partie& partie, magic::JoueurId joueur, const std::string& type) {
    for (magic::ObjetId id : partie.etat().joueurs[joueur].zone(magic::Zone::Main)) {
        if (partie.etat().objets[id].carte->ligneType == type) return id;
    }
    return magic::kAucunObjet;
}

static void testPrioriteEtChangementDEtape() {
    magic::Partie partie(creerDecks(), 1);
    verifier(partie.etat().joueurAvecPriorite == 0 && partie.etat().joueurAttendu == 0, "Alice a la priorité");

    magic::Resultat premiere = partie.appliquer(0, magic::Action::passerPriorite());
    verifier(premiere.accepte && premiere.evenements.size() == 1 && premiere.evenements[0].regle == "passer_priorite", "événement passer_priorite");
    verifier(partie.etat().etape == magic::Etape::Entretien, "l'étape ne change pas après une seule passe");
    verifier(partie.etat().joueurAvecPriorite == 1 && partie.etat().joueurAttendu == 1, "Bob reçoit la priorité");

    verifier(partie.appliquer(0, magic::Action::passerPriorite()).regle == "pas_la_priorite", "Alice n'a plus la priorité");

    partie.appliquer(1, magic::Action::passerPriorite());
    verifier(partie.etat().etape == magic::Etape::Pioche, "deux passes de suite : étape suivante");
    verifier(partie.etat().joueurAvecPriorite == 0 && partie.etat().passesConsecutives == 0, "Alice reçoit la priorité de la nouvelle étape");
}

static void testUneReponseRemetLesPassesAZero() {
    magic::Partie partie(decksPourLaPile(), 1);
    const magic::ObjetId ours = carteEnMain(partie, 1, "Creature — Bear");

    partie.appliquer(0, magic::Action::passerPriorite());
    verifier(partie.etat().passesConsecutives == 1, "Alice a passé");
    partie.modeBac(true);
    partie.appliquer(1, magic::Action::empiler(ours));
    partie.modeBac(false);
    verifier(partie.etat().passesConsecutives == 0, "la réponse de Bob annule le passage d'Alice");

    partie.appliquer(1, magic::Action::passerPriorite());
    verifier(partie.etat().pile.size() == 1, "Bob seul a passé : la pile reste");
    partie.appliquer(0, magic::Action::passerPriorite());
    verifier(partie.etat().pile.empty(), "Alice et Bob ont passé : la pile se résout");
}

static void testPileEtResolution() {
    magic::Partie partie(decksPourLaPile(), 1);
    const magic::ObjetId eclair = carteEnMain(partie, 0, "Instant");
    const magic::ObjetId ours = carteEnMain(partie, 1, "Creature — Bear");

    partie.modeBac(true);
    magic::Resultat a = partie.appliquer(0, magic::Action::empiler(eclair));
    verifier(a.accepte && a.evenements[0].regle == "empiler", "Alice met l'éphémère sur la pile");
    partie.appliquer(1, magic::Action::empiler(ours));
    partie.modeBac(false);
    verifier(partie.etat().pile.size() == 2 && partie.etat().pile.back().source == ours, "l'ours de Bob est au sommet");
    verifier(partie.etat().objets[ours].zone == magic::Zone::Pile, "la carte est dans la zone pile");
    verifier(partie.etat().joueurAttendu == 1, "Bob, qui vient d'empiler, a la priorité");

    partie.appliquer(1, magic::Action::passerPriorite());
    verifier(partie.etat().pile.size() == 2 && partie.etat().joueurAttendu == 0, "une seule passe : Alice reçoit la priorité");
    magic::Resultat resolution = partie.appliquer(0, magic::Action::passerPriorite());
    verifier(partie.etat().pile.size() == 1, "deux passes : le sommet se résout");
    verifier(resolution.evenements.size() == 3 && resolution.evenements[1].regle == "resolution", "événement resolution");
    verifier(resolution.evenements[1].cause == resolution.evenements[0].id, "la résolution a pour cause la dernière passe");
    verifier(resolution.evenements[2].regle == "deplacer" && resolution.evenements[2].cause == resolution.evenements[1].id, "le déplacement a pour cause la résolution");
    verifier(partie.etat().objets[ours].zone == magic::Zone::ChampDeBataille, "la créature entre sur le champ de bataille");
    verifier(partie.etat().joueurAttendu == 0 && partie.etat().etape == magic::Etape::Entretien, "le joueur actif reçoit la priorité, même étape");

    partie.appliquer(0, magic::Action::passerPriorite());
    partie.appliquer(1, magic::Action::passerPriorite());
    verifier(partie.etat().pile.empty(), "la pile est vide");
    verifier(partie.etat().objets[eclair].zone == magic::Zone::Cimetiere, "l'éphémère va au cimetière");
    verifier(partie.etat().etape == magic::Etape::Entretien, "tant que la pile se vide, l'étape ne change pas");

    avancerEtape(partie);
    verifier(partie.etat().etape == magic::Etape::Pioche, "puis l'étape change");
}

static void testTerrainRefuseAvecUnePileNonVide() {
    magic::Partie partie(decksPourLaPile(), 1);
    allerEn(partie, magic::Etape::Principale1);
    const magic::ObjetId terrain = carteEnMain(partie, 0, "Basic Land — Plains");
    const magic::ObjetId eclair = carteEnMain(partie, 0, "Instant");

    partie.modeBac(true);
    partie.appliquer(0, magic::Action::empiler(eclair));
    partie.modeBac(false);
    magic::Resultat refus = partie.appliquer(0, magic::Action::jouerTerrain(terrain));
    verifier(!refus.accepte && refus.regle == "terrain_pile_non_vide", "pas de terrain tant que la pile n'est pas vide");

    partie.appliquer(0, magic::Action::passerPriorite());
    partie.appliquer(1, magic::Action::passerPriorite());
    verifier(partie.appliquer(0, magic::Action::jouerTerrain(terrain)).accepte, "le terrain se joue une fois la pile résolue");
}

int main() {
    testPrioriteEtChangementDEtape();
    testUneReponseRemetLesPassesAZero();
    testPileEtResolution();
    testTerrainRefuseAvecUnePileNonVide();
    return resumer();
}
