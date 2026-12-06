#include "magic/Game.hpp"

#include <ctime>
#include <stdexcept>

#include "magic/Explicateur.hpp"

namespace magic {

Game::Game(const std::vector<Deck>& decks) : decks_(decks) {}

void Game::lancer() {
    lancer(static_cast<unsigned>(std::time(nullptr)));
}

void Game::lancer(unsigned graine) {
    graine_ = graine;
    partie_ = std::make_unique<Partie>(decks_, graine_);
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
