#include "magic/Partie.hpp"

#include <cstdlib>
#include <stdexcept>
#include <utility>

#include "Tools.hpp"
#include "magic/Capacite.hpp"
#include "magic/Executeur.hpp"
#include "magic/Explicateur.hpp"

namespace magic {

static const int kPassesMaximum = 1000;

Partie::Partie(const std::vector<Deck>& decks, unsigned graine, std::unique_ptr<Arbitre> arbitre, const Options& options)
    : arbitre_(std::move(arbitre)) {
    std::srand(graine);  // même graine, même mélange
    etat_.modeBac = options.modeBac;
    for (const Deck& deck : decks) {
        Joueur joueur;
        joueur.nom = deck.joueur;
        etat_.joueurs.push_back(joueur);
    }

    Operation operation(etat_, journal_, arbitre_.get());
    for (JoueurId id = 0; id < etat_.nbJoueurs(); ++id) {
        for (const Carte& carte : decks[id].cartes) {
            etat_.creerObjet(std::make_shared<const Carte>(carte), id, Zone::Bibliotheque);
        }
        etat_.melanger(etat_.joueurs[id].zone(Zone::Bibliotheque));
    }

    JoueurId premier = options.premierJoueur;
    if (premier < 0 || premier >= etat_.nbJoueurs()) {
        premier = etat_.tirer(etat_.nbJoueurs());
        operation.noter("premier_joueur", {{"joueur", premier}});
    }
    etat_.joueurActif = premier;
    etat_.donnerPriorite(premier);

    for (JoueurId id = 0; id < etat_.nbJoueurs(); ++id) {
        int piochees = 0;
        while (piochees < options.mainInitiale && etat_.piocher(id) != kAucunObjet) {
            ++piochees;
        }
        operation.noter("mise_en_place", {{"joueur", id}, {"cartes", piochees}});
    }

    if (options.mulligan) {
        etat_.miseEnPlace.active = true;
        etat_.miseEnPlace.mainInitiale = options.mainInitiale;
        etat_.miseEnPlace.decideur = premier;
        etat_.miseEnPlace.mulligans = std::vector<int>(etat_.nbJoueurs(), 0);
        etat_.joueurAttendu = premier;
        return;
    }

    commencerPartie(operation);
    stabiliser(operation, 0);
}

Resultat Partie::appliquer(JoueurId joueur, const Action& action) {
    ActionJouee jouee;
    jouee.joueur = joueur;
    jouee.action = action;
    historique_.push_back(jouee);

    Resultat resultat;
    const int debut = journal_.evenements.size();

    Operation operation(etat_, journal_, arbitre_.get());
    const Verdict verdict = arbitre_->valider(etat_, joueur, action);
    if (verdict.refuse()) {
        std::map<std::string, int> parametres = verdict.parametres;
        if (etat_.joueurValide(joueur)) parametres["joueur"] = joueur;
        const int id = operation.noter("refus", verdict.regle, parametres, "arbitre");
        resultat.regle = verdict.regle;
        resultat.parametres = verdict.parametres;
        resultat.refus = journal_.evenements[id].texte;
        resultat.partieTerminee = etat_.partieTerminee;
        resultat.vainqueur = etat_.vainqueur;
        resultat.evenements.push_back(journal_.evenements[id]);
        return resultat;
    }

    executer(operation, joueur, action);
    stabiliser(operation, debut);

    resultat.accepte = true;
    resultat.partieTerminee = etat_.partieTerminee;
    resultat.vainqueur = etat_.vainqueur;
    const int fin = journal_.evenements.size();
    for (int i = debut; i < fin; ++i) {
        resultat.evenements.push_back(journal_.evenements.at(i));
    }
    return resultat;
}

void Partie::stabiliser(Operation& operation, int curseur) {
    for (int passe = 0; passe < kPassesMaximum; ++passe) {
        while (curseur < static_cast<int>(journal_.evenements.size())) {
            const Evenement evenement = journal_.evenements[curseur];
            operation.cause = evenement.id;
            operation.auteur = "arbitre";
            arbitre_->reagir(etat_, evenement, operation);
            ++curseur;
        }
        operation.cause = -1;
        operation.auteur = "arbitre";

        const bool change = arbitre_->verifierEtat(etat_, operation);
        operation.auteur = "moteur";
        if (!change && curseur == static_cast<int>(journal_.evenements.size())) {
            if (empilerLesDeclencheurs(operation)) continue;
            return;
        }
    }
    throw std::runtime_error("L'arbitre ne se stabilise pas.");
}

static bool coutAPayer(const Etat& etat, JoueurId joueur, ObjetId objet, int capacite, Cout& cout) {
    if (!etat.joueurValide(joueur) || !etat.objetValide(objet)) return false;
    if (capacite < 0) {
        cout = cout_effectif(etat, joueur, objet);  // avec les réductions (Affinity)
        return true;
    }
    const std::vector<Capacite> capacites = lireCapacites(*etat.objets[objet].carte);
    if (capacite >= static_cast<int>(capacites.size())) return false;
    cout = capacites[capacite].cout;
    return true;
}

int manaManquant(const Etat& etat, JoueurId joueur, ObjetId objet, int capacite, int valeurX) {
    Cout cout;
    if (!coutAPayer(etat, joueur, objet, capacite, cout)) return 0;
    std::vector<int> depense;
    int manque = 0;
    payerCout(etat.joueurs[joueur].reserve, cout, valeurX, depense, manque);
    return manque;
}

int energieManquante(const Etat& etat, JoueurId joueur, ObjetId objet, int capacite) {
    Cout cout;
    if (!coutAPayer(etat, joueur, objet, capacite, cout)) return 0;
    const int manque = cout.energie - etat.joueurs[joueur].energie;
    return manque > 0 ? manque : 0;
}

int xMaximum(const Etat& etat, JoueurId joueur, ObjetId objet) {
    Cout cout;
    if (!coutAPayer(etat, joueur, objet, -1, cout) || manaManquant(etat, joueur, objet) > 0) return -1;
    if (cout.x == 0) return 0;
    int totalReserve = 0;
    for (int quantite : etat.joueurs[joueur].reserve) totalReserve += quantite;
    int x = 0;
    while (x < totalReserve && manaManquant(etat, joueur, objet, -1, x + 1) == 0) ++x;
    return x;
}

std::vector<std::vector<Cible>> Partie::ciblesPossibles(JoueurId joueur, ObjetId objet, int mode, int capacite) const {
    std::vector<std::vector<Cible>> resultat;
    if (!etat_.joueurValide(joueur) || !etat_.objetValide(objet)) return resultat;

    std::vector<Exigence> exigences;
    if (capacite < 0) {
        exigences = lireExigences(*etat_.objets[objet].carte, mode);
    } else {
        const std::vector<Capacite> capacites = lireCapacites(*etat_.objets[objet].carte);
        if (capacite < static_cast<int>(capacites.size())) exigences = lireExigencesDeLEffet(capacites[capacite].effet);
    }
    for (const Exigence& exigence : exigences) {
        resultat.push_back(cibles_possibles(etat_, joueur, objet, exigence));
    }
    return resultat;
}

}
