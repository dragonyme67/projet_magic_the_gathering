#include "magic/Game.hpp"

#include <ctime>
#include <stdexcept>

#include "magic/Explicateur.hpp"
#include "magic/ValidateurDeck.hpp"

namespace magic {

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
    partie_ = std::make_unique<Partie>(decks_, graine_, std::make_unique<ArbitreBasique>(), options_);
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

std::vector<std::vector<Cible>> Game::ciblesPossibles(JoueurId joueur, ObjetId objet, int mode) const {
    exigerPartie();
    return partie_->ciblesPossibles(joueur, objet, mode);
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
