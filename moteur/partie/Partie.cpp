#include "partie/Partie.hpp"

#include "ReglesREGLES.hh"
#include "actions/DebutDePartie.hpp"
#include "actions/TesterCible.hpp"
#include "cartes/CapaciteActivee.hpp"
#include "cartes/CapaciteLoyaute.hpp"
#include "codes/Zones.hpp"
#include "codes/Evenements.hpp"
#include "partie/MiseEnPlace.hpp"
#include "store/Enregistreur.hpp"
#include "store/Projection.hpp"
#include "store/Relecture.hpp"

Partie::Partie(const std::vector<Deck>& decks, unsigned graine, const std::vector<std::shared_ptr<const Carte>>& jetons) : hasard_(graine) {
    etat_ = miseEnPlace(decks, hasard_);
    etat_.jetons = jetons;
    appliquer(0, DebutDePartie());
}


Partie::Partie(const Etat& depart) : etat_(depart), hasard_(1) {}

Resultat Partie::jouer(int joueur, const Action& action, Etat& etat, Journal& journal, Hasard& hasard,
                       std::vector<LigneDeTrace>* traces) const {
    Resultat resultat;
    resultat.premierEvenement = journal.evenements.size();
    Hasard hasardAvant = hasard;
    Relecture relecture(etat);
    chr::Shared_obj<REGLES> store = REGLES::create(journal, hasard, relecture);
    relecture.relier(*store);

    projeter(etat, *store);
    std::unique_ptr<Enregistreur> enregistreur;
    if (traces != nullptr) {
        enregistreur = std::make_unique<Enregistreur>(journal, *traces);
    }
    store->demandeur(joueur);
    action.demander(joueur, *store);
    enregistreur.reset();
    store->relire();

    if (relecture.aRefuse()) {
        journal.annulerDepuis(resultat.premierEvenement);
        if (traces != nullptr) {
            for (LigneDeTrace& ligne : *traces) {
                ligne.evenement = resultat.premierEvenement;    // événement du refus
            }
        }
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
    std::shared_ptr<std::vector<LigneDeTrace>> lignes = std::make_shared<std::vector<LigneDeTrace>>();
    Resultat resultat = jouer(joueur, action, etat_, journal_, hasard_, lignes.get());
    traces_.push_back(lignes);
    return resultat;
}

Resultat Partie::essayer(int joueur, const Action& action) const {
    Etat etat = etat_;
    Journal journal = journal_;
    Hasard hasard = hasard_;
    return jouer(joueur, action, etat, journal, hasard, nullptr);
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
        if (candidat.zone == zone_champ_de_bataille || candidat.zone == zone_cimetiere || candidat.zone == zone_pile) {
            candidats.push_back(Cible{false, candidat.id});
        }
    }
    for (int rang = 0; rang < exigences->size(); rang++) {
        if ((*exigences)[rang].enNombreVariable()) {
            continue;       // demandées par le moteur après le lancement
        }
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

std::vector<LigneDeTrace> Partie::tracesDe(int numero) const {
    std::vector<LigneDeTrace> lignes;
    for (const std::shared_ptr<const std::vector<LigneDeTrace>>& coup : traces_) {
        for (const LigneDeTrace& ligne : *coup) {
            if (ligne.evenement == numero) {
                lignes.push_back(ligne);
            }
        }
    }
    return lignes;
}
