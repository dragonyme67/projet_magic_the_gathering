#include "magic/Partie.hpp"
#include "magic/Executeur.hpp"

#include <cstdlib>
#include <utility>

namespace magic {

Partie::Partie(const std::vector<Deck>& decks, unsigned graine,
               std::unique_ptr<Arbitre> arbitre, int mainInitiale)
    : arbitre_(std::move(arbitre)) {
    std::srand(graine);  // même graine = même mélange
    for (const Deck& deck : decks) {
        Joueur joueur;
        joueur.nom = deck.joueur;
        etat_.joueurs.push_back(joueur);
    }

    for (JoueurId id = 0; id < etat_.nbJoueurs(); ++id) {
        for (const Carte& carte : decks[id].cartes) {
            etat_.creerObjet(std::make_shared<const Carte>(carte), id, Zone::Bibliotheque);
        }
        melanger(etat_.joueurs[id].zone(Zone::Bibliotheque));

        int piochees = 0;
        while (piochees < mainInitiale && etat_.piocher(id) != kAucunObjet) {
            ++piochees;
        }
        journal_.noter("mise_en_place", {{"joueur", id}, {"cartes", piochees}}, decks[id].joueur + " mélange son deck et pioche " + std::to_string(piochees) + " cartes.");
    }
}

Resultat Partie::appliquer(JoueurId joueur, const Action& action) {
    Resultat resultat;
    const int debut = journal_.evenements.size();

    if (!etat_.joueurValide(joueur)) {
        resultat.refus = "Joueur inconnu.";
        return resultat;
    }

    std::string refus = arbitre_->valider(etat_, joueur, action);
    if (refus.empty()) refus = executer(etat_, journal_, joueur, action);
    if (!refus.empty()) {
        resultat.refus = refus;
        return resultat;
    }

    resultat.accepte = true;
    const int fin = journal_.evenements.size();
    for (int i = debut; i < fin; ++i) {
        resultat.evenements.push_back(journal_.evenements.at(i));
    }
    return resultat;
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
