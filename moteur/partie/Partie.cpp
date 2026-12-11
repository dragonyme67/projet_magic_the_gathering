#include "partie/Partie.hpp"

#include "ReglesREGLES.hh"
#include "actions/DebutDePartie.hpp"
#include "codes/Evenements.hpp"
#include "partie/MiseEnPlace.hpp"
#include "store/Projection.hpp"
#include "store/Relecture.hpp"

Partie::Partie(const std::vector<Deck>& decks, unsigned graine) : hasard_(graine) {
    etat_ = miseEnPlace(decks, hasard_);
    appliquer(0, DebutDePartie());
}


Partie::Partie(const Etat& depart) : etat_(depart), hasard_(1) {}

Resultat Partie::jouer(int joueur, const Action& action, Etat& etat, Journal& journal, Hasard& hasard) const {
    Resultat resultat;
    resultat.premierEvenement = journal.evenements.size();
    Hasard hasardAvant = hasard;
    Relecture relecture(etat);
    chr::Shared_obj<REGLES> store = REGLES::create(journal, hasard, relecture);

    projeter(etat, *store);
    store->demandeur(joueur);
    // en dernier : règles se déclenchent à son arrivée
    action.demander(joueur, *store);
    store->relire();

    if (relecture.aRefuse()) {
        journal.annulerDepuis(resultat.premierEvenement);
        hasard = hasardAvant;
        resultat.refus = relecture.codeDuRefus();
        resultat.valeurDuRefus = relecture.valeurDuRefus();
        journal.ajouter(evenement_refus, -1, resultat.refus, resultat.valeurDuRefus);
        return resultat;
    }
    etat = relecture.etat();
    resultat.accepte = true;
    return resultat;
}

Resultat Partie::appliquer(int joueur, const Action& action) {
    return jouer(joueur, action, etat_, journal_, hasard_);
}

Resultat Partie::essayer(int joueur, const Action& action) const {
    Etat etat = etat_;
    Journal journal = journal_;
    Hasard hasard = hasard_;
    return jouer(joueur, action, etat, journal, hasard);
}

const Etat& Partie::etat() const {
    return etat_;
}

const Journal& Partie::journal() const {
    return journal_;
}
