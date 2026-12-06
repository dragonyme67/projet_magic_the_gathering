#include "Test.hpp"

#include <iostream>

static int echecs = 0;

void verifier(bool condition, const std::string& message) {
    if (!condition) {
        std::cout << "ECHEC : " << message << std::endl;
        ++echecs;
    }
}

int resumer() {
    if (echecs == 0) std::cout << "Tous les tests passent." << std::endl;
    return echecs == 0 ? 0 : 1;
}

std::vector<magic::Deck> creerDecks(int cartesParDeck, const std::string& ligneType) {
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

std::vector<magic::Deck> creerDecksDeTerrains(const std::string& ligneType, const std::string& texteOracle) {
    std::vector<magic::Deck> decks = creerDecks(10, ligneType);
    for (magic::Deck& deck : decks) {
        for (magic::Carte& carte : deck.cartes) carte.texteOracle = texteOracle;
    }
    return decks;
}

magic::Resultat avancerEtape(magic::Partie& partie) {
    magic::Resultat total;
    const magic::Etape depart = partie.etat().etape;
    const int tour = partie.etat().tour;
    for (int i = 0; i < 4 && partie.etat().etape == depart && partie.etat().tour == tour; ++i) {
        if (partie.etat().choix.actif) {
            // défausse demandée au nettoyage : les premières cartes proposées
            const magic::ChoixEnAttente& choix = partie.etat().choix;
            std::vector<int> reponse(choix.options.begin(), choix.options.begin() + choix.min);
            partie.appliquer(choix.joueur, magic::Action::choisir(reponse));
            continue;
        }
        if (partie.etat().declaration != magic::Declaration::Aucune) {
            // pas d'attaque et pas de blocage
            const magic::Action rien = partie.etat().declaration == magic::Declaration::Attaquants
                                           ? magic::Action::declarerAttaquants(std::vector<magic::Lien>())
                                           : magic::Action::declarerBloqueurs(std::vector<magic::Lien>());
            partie.appliquer(partie.etat().joueurAttendu, rien);
            continue;
        }
        magic::Resultat passe = partie.appliquer(partie.etat().joueurAttendu, magic::Action::passerPriorite());
        total.accepte = passe.accepte;
        for (const magic::Evenement& e : passe.evenements) total.evenements.push_back(e);
    }
    return total;
}

void allerEn(magic::Partie& partie, magic::Etape etape) {
    for (int i = 0; i < 60 && partie.etat().etape != etape; ++i) avancerEtape(partie);
    verifier(partie.etat().etape == etape, "l'étape voulue est atteinte");
}
