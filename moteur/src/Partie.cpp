#include "magic/Partie.hpp"

#include <cstdlib>
#include <stdexcept>
#include <utility>

#include "magic/Executeur.hpp"
#include "magic/Explicateur.hpp"

namespace magic {

static const int kPassesMaximum = 1000;

Partie::Partie(const std::vector<Deck>& decks, unsigned graine,
               std::unique_ptr<Arbitre> arbitre, int mainInitiale)
    : arbitre_(std::move(arbitre)) {
    std::srand(graine);  // même graine = même mélange
    for (const Deck& deck : decks) {
        Joueur joueur;
        joueur.nom = deck.joueur;
        etat_.joueurs.push_back(joueur);
    }

    Effets fx(etat_, journal_);
    for (JoueurId id = 0; id < etat_.nbJoueurs(); ++id) {
        for (const Carte& carte : decks[id].cartes) {
            etat_.creerObjet(std::make_shared<const Carte>(carte), id, Zone::Bibliotheque);
        }
        melanger(etat_.joueurs[id].zone(Zone::Bibliotheque));

        int piochees = 0;
        while (piochees < mainInitiale && etat_.piocher(id) != kAucunObjet) {
            ++piochees;
        }
        fx.noter("mise_en_place", {{"joueur", id}, {"cartes", piochees}}, decks[id].joueur + " mélange son deck et pioche " + std::to_string(piochees) + " cartes.");
    }
}

Resultat Partie::appliquer(JoueurId joueur, const Action& action) {
    Resultat resultat;
    const int debut = journal_.evenements.size();

    const Verdict verdict = arbitre_->valider(etat_, joueur, action);
    if (verdict.refuse()) {
        resultat.regle = verdict.regle;
        resultat.parametres = verdict.parametres;
        resultat.refus = Explicateur::refus(verdict.regle);
        return resultat;
    }

    Effets fx(etat_, journal_);
    executer(fx, joueur, action);
    stabiliser(fx, debut);

    resultat.accepte = true;
    const int fin = journal_.evenements.size();
    for (int i = debut; i < fin; ++i) {
        resultat.evenements.push_back(journal_.evenements.at(i));
    }
    return resultat;
}

void Partie::stabiliser(Effets& fx, int curseur) {
    for (int passe = 0; passe < kPassesMaximum; ++passe) {
        while (curseur < static_cast<int>(journal_.evenements.size())) {
            const Evenement evenement = journal_.evenements[curseur];
            fx.cause = evenement.id;
            arbitre_->reagir(etat_, evenement, fx);
            ++curseur;
        }
        fx.cause = -1;

        const bool change = arbitre_->verifierEtat(etat_, fx);
        if (!change && curseur == static_cast<int>(journal_.evenements.size())) return;
    }
    throw std::runtime_error("L'arbitre ne se stabilise pas.");
}

int Partie::tirer(int max) {
    return std::rand() % max;
}

// Fisher-Yates
void Partie::melanger(std::vector<ObjetId>& cartes) {
    const int taille = cartes.size();
    for (int i = taille - 1; i > 0; --i) {
        const int j = tirer(i + 1);
        const ObjetId temporaire = cartes[i];
        cartes[i] = cartes[j];
        cartes[j] = temporaire;
    }
}

}
