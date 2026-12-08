#include "magic/Game.hpp"

#include <ctime>
#include <stdexcept>

#include "magic/ArbitreChr.hpp"
#include "magic/Explicateur.hpp"
#include "magic/ValidateurDeck.hpp"

namespace magic {

static const int kPassesPourUneResolution = 4;

Game::Game(const std::vector<Deck>& decks) : decks_(decks) {}

void Game::lancer() {
    lancer(static_cast<unsigned>(std::time(nullptr)));
}

void Game::lancer(unsigned graine) {
    lancer(graine, Options::reglesCompletes());
}

void Game::lancer(unsigned graine, const Options& options) {
    for (const Deck& deck : decks_) {
        const std::string raison = validerDeck(deck);
        if (!raison.empty()) throw std::invalid_argument(raison);
    }
    graine_ = graine;
    options_ = options;
    partie_ = std::make_unique<Partie>(decks_, graine_, std::make_unique<ArbitreChr>(), options_);
}

Sauvegarde Game::sauvegarde() const {
    exigerPartie();
    Sauvegarde sauvegarde;
    sauvegarde.graine = graine_;
    sauvegarde.options = options_;
    sauvegarde.options.modeBac = partie_->etat().modeBac;  // une partie jouée en bac à sable ne se rejoue pas toujours à l'identique
    sauvegarde.actions = partie_->historique();
    return sauvegarde;
}

void Game::reprendre(const Sauvegarde& sauvegarde) {
    lancer(sauvegarde.graine, sauvegarde.options);
    for (const ActionJouee& jouee : sauvegarde.actions) partie_->appliquer(jouee.joueur, jouee.action);
}

void Game::terminer() {
    partie_.reset();
}

void Game::modeBac(bool actif) {
    exigerPartie();
    partie_->modeBac(actif);
}

std::vector<std::vector<Cible>> Game::ciblesPossibles(JoueurId joueur, ObjetId objet, int mode, int capacite) const {
    exigerPartie();
    return partie_->ciblesPossibles(joueur, objet, mode, capacite);
}

Resultat Game::appliquer(JoueurId joueur, const Action& action) {
    if (!enCours()) {
        Resultat resultat;
        resultat.regle = "aucune_partie";
        resultat.refus = Explicateur::texte("aucune_partie");
        return resultat;
    }
    return partie_->appliquer(joueur, action);
}

Resultat Game::avancerJusqua(Etape etape) {
    Resultat total;
    if (!enCours()) {
        total.regle = "aucune_partie";
        total.refus = Explicateur::texte("aucune_partie");
        return total;
    }

    total.accepte = true;
    for (int i = 0; i < 60; ++i) {
        const Etat& e = partie_->etat();
        const bool attend = e.partieTerminee || e.choix.actif || e.declaration != Declaration::Aucune || e.miseEnPlace.active || !e.pile.empty();
        if (e.etape == etape || attend) break;

        const Resultat passe = partie_->appliquer(e.joueurAttendu, Action::passerPriorite());
        for (const Evenement& evenement : passe.evenements) total.evenements.push_back(evenement);
        if (!passe.accepte) {
            total.accepte = false;
            total.regle = passe.regle;
            total.refus = passe.refus;
            break;
        }
    }
    total.partieTerminee = partie_->etat().partieTerminee;
    total.vainqueur = partie_->etat().vainqueur;
    return total;
}

Resultat Game::resoudrePile() {
    Resultat total;
    if (!enCours()) {
        total.regle = "aucune_partie";
        total.refus = Explicateur::texte("aucune_partie");
        return total;
    }

    total.accepte = true;
    const int depart = partie_->etat().pile.size();
    for (int i = 0; i < kPassesPourUneResolution; ++i) {
        const Etat& e = partie_->etat();
        const bool attend = e.partieTerminee || e.choix.actif || e.declaration != Declaration::Aucune || e.miseEnPlace.active;
        if (attend || static_cast<int>(e.pile.size()) < depart || e.pile.empty()) break;

        const Resultat passe = partie_->appliquer(e.joueurAttendu, Action::passerPriorite());
        for (const Evenement& evenement : passe.evenements) total.evenements.push_back(evenement);
        if (!passe.accepte) {
            total.accepte = false;
            total.regle = passe.regle;
            total.refus = passe.refus;
            break;
        }
    }
    total.partieTerminee = partie_->etat().partieTerminee;
    total.vainqueur = partie_->etat().vainqueur;
    return total;
}

const Etat& Game::etat() const {
    exigerPartie();
    return partie_->etat();
}

const std::vector<Evenement>& Game::journal() const {
    exigerPartie();
    return partie_->journal();
}

void Game::exigerPartie() const {
    if (!enCours()) throw std::runtime_error(Explicateur::texte("aucune_partie"));
}

}
