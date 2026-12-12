#include "partie/Partie.hpp"

#include "ReglesREGLES.hh"
#include "actions/DebutDePartie.hpp"
#include "actions/TesterCible.hpp"
#include "cartes/CapaciteActivee.hpp"
#include "cartes/CapaciteLoyaute.hpp"
#include "codes/Zones.hpp"
#include "codes/Evenements.hpp"
#include "partie/MiseEnPlace.hpp"
#include "store/Projection.hpp"
#include "store/Relecture.hpp"

Partie::Partie(const std::vector<Deck>& decks, unsigned graine, const std::vector<std::shared_ptr<const Carte>>& jetons) : hasard_(graine) {
    etat_ = miseEnPlace(decks, hasard_);
    etat_.jetons = jetons;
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

std::vector<Caracteristiques> Partie::caracteristiques() const {
    Journal journal = journal_;
    Hasard hasard = hasard_;
    Relecture relecture(etat_);
    chr::Shared_obj<REGLES> store = REGLES::create(journal, hasard, relecture);
    projeter(etat_, *store);
    store->relire();
    return relecture.caracteristiques();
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

std::vector<std::vector<Cible>> Partie::ciblesPossibles(int joueur, int objet, int mode, int capacite) const {
    std::vector<std::vector<Cible>> possibles;
    if (objet < 0 || objet >= etat_.objets.size()) {
        return possibles;
    }
    const Carte& carte = *etat_.objets[objet].carte;
    if (!carte.modes.empty() && (mode < 0 || mode >= carte.modes.size())) {
        return possibles;
    }
    const std::vector<ExigenceDeCible>* exigences = carte.modes.empty() ? &carte.cibles : &carte.modes[mode].cibles;
    if (capacite >= 0) {
        const Capacite* trouvee = capacite < carte.capacites.size() ? carte.capacites[capacite].get() : nullptr;
        const CapaciteActivee* activee = dynamic_cast<const CapaciteActivee*>(trouvee);
        const CapaciteLoyaute* loyaute = dynamic_cast<const CapaciteLoyaute*>(trouvee);
        if (activee == nullptr && loyaute == nullptr) {
            return possibles;
        }
        exigences = activee != nullptr ? &activee->cibles() : &loyaute->cibles();
    }
    std::vector<Cible> candidats;
    for (int j = 0; j < etat_.joueurs.size(); j++) {
        candidats.push_back(Cible{true, j});
    }
    for (const Objet& candidat : etat_.objets) {
        if (candidat.zone == zone_champ_de_bataille) {
            candidats.push_back(Cible{false, candidat.id});
        }
    }
    for (int rang = 0; rang < exigences->size(); rang++) {
        std::vector<Cible> legales;
        for (const Cible& candidat : candidats) {
            if (essayer(joueur, TesterCible(objet, mode, rang, candidat, capacite)).accepte) {
                legales.push_back(candidat);
            }
        }
        possibles.push_back(legales);
    }
    return possibles;
}

const Etat& Partie::etat() const {
    return etat_;
}

const Journal& Partie::journal() const {
    return journal_;
}
