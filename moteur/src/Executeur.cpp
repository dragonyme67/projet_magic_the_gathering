#include "magic/Executeur.hpp"

#include "Tools.hpp"
#include "magic/Capacite.hpp"

namespace magic {

static const int kTailleDeMain = 7;

static Etape etapeSuivante(const Etat& etat) {
    switch (etat.etape) {
        case Etape::Degagement:       return Etape::Entretien;
        case Etape::Entretien:        return Etape::Pioche;
        case Etape::Pioche:           return Etape::Principale1;
        case Etape::Principale1:      return Etape::DebutCombat;
        case Etape::DebutCombat:      return Etape::Attaquants;
        case Etape::Attaquants:       return Etape::Bloqueurs;
        case Etape::Bloqueurs:        return une_creature_a_l_initiative(etat) ? Etape::DegatsInitiative : Etape::Degats;
        case Etape::DegatsInitiative: return Etape::Degats;
        case Etape::Degats:           return Etape::FinCombat;
        case Etape::FinCombat:        return Etape::Principale2;
        case Etape::Principale2:      return Etape::Fin;
        case Etape::Fin:              return Etape::Nettoyage;
        case Etape::Nettoyage:        return Etape::Degagement;
    }
    return Etape::Degagement;
}

static void entrerEtape(Operation& operation, Etape etape, int cause);

// à deux joueurs : l'adversaire du joueur actif
static JoueurId defenseur(const Etat& etat) {
    return (etat.joueurActif + 1) % etat.nbJoueurs();
}

static void terminerNettoyage(Operation& operation) {
    const int fin = operation.finDuTour(operation.etat.joueurActif);
    entrerEtape(operation, Etape::Degagement, fin);
}

// défausse jusqu'à la taille de main maximale (au choix du joueur), puis fin du tour
static void nettoyer(Operation& operation) {
    operation.retirerDegats();
    operation.retirerEffetsDeFinDeTour();
    const JoueurId actif = operation.etat.joueurActif;
    const std::vector<ObjetId>& main = operation.etat.joueurs[actif].zone(Zone::Main);
    const int exces = static_cast<int>(main.size()) - kTailleDeMain;
    if (exces > 0) {
        operation.demanderChoix(GenreChoix::Defausse, actif, main, exces, exces, kAucunObjet);
        return;
    }
    terminerNettoyage(operation);
}

// Actions de tour de l'étape, puis enchaînement des étapes où personne ne reçoit la priorité
static void entrerEtape(Operation& operation, Etape etape, int cause) {
    operation.cause = cause;
    const int debut = operation.entrerEtape(etape);
    operation.cause = debut;
    operation.viderReserves();

    const JoueurId actif = operation.etat.joueurActif;
    operation.etat.passesConsecutives = 0;
    operation.etat.donnerPriorite(actif);
    switch (etape) {
        case Etape::Degagement:
            operation.degager(actif);
            entrerEtape(operation, Etape::Entretien, debut);
            break;
        case Etape::Pioche:
            if (operation.etat.tour == 1) operation.sauterPioche(actif);
            else operation.piocher(actif);
            break;
        case Etape::Attaquants:
            if (existe_attaquant_possible(operation.etat, actif)) {
                operation.etat.declaration = Declaration::Attaquants;
                operation.etat.joueurAttendu = actif;
            } else {
                entrerEtape(operation, Etape::FinCombat, debut);
            }
            break;
        case Etape::Bloqueurs:
            if (existe_bloqueur_possible(operation.etat, defenseur(operation.etat))) {
                operation.etat.declaration = Declaration::Bloqueurs;
                operation.etat.joueurAttendu = defenseur(operation.etat);
            }
            break;
        case Etape::Principale2:
            operation.etat.combat = Combat();
            break;
        case Etape::Nettoyage:
            nettoyer(operation);
            break;
        default:
            break;
    }
}

// priorité au joueur suivant ; quand tous ont passé : résolution du sommet de la pile, sinon étape suivante
static void executerPasserPriorite(Operation& operation, JoueurId joueur) {
    Etat& etat = operation.etat;
    const int passe = operation.passerPriorite(joueur);
    operation.cause = passe;

    if (etat.passesConsecutives < etat.nbJoueurs()) {
        etat.donnerPriorite((joueur + 1) % etat.nbJoueurs());
        return;
    }

    etat.passesConsecutives = 0;
    if (!etat.pile.empty()) {
        operation.resoudreSommet();
        etat.donnerPriorite(etat.joueurActif);
        return;
    }
    const int fin = operation.finEtape(etat.joueurActif);
    entrerEtape(operation, etapeSuivante(etat), fin);
}

static void executerCapaciteMana(Operation& operation, JoueurId joueur, const Action& action) {
    std::vector<Capacite> capacitesDeMana;
    for (const Capacite& capacite : lireCapacites(*operation.etat.objets[action.objet].carte)) {
        if (capacite.genre == GenreCapacite::Mana) capacitesDeMana.push_back(capacite);
    }
    const Capacite& capacite = capacitesDeMana[action.capacite];
    const std::vector<Mana> possibles = capacite.mana();
    const Mana mana = action.mana == Mana::Nombre ? possibles[0] : action.mana;

    const int racine = capacite.cout.engager ? operation.engager(joueur, action.objet, true) : -1;
    operation.cause = racine;
    if (capacite.cout.energie > 0) operation.payerEnergie(joueur, action.objet, capacite.cout.energie);
    operation.produireMana(joueur, action.objet, mana);
    if (capacite.cout.engager) {
        operation.etat.objets[action.objet].manaProduit = mana;
        operation.etat.objets[action.objet].energiePayeePourMana = capacite.cout.energie;
    }
}

static void executerDegager(Operation& operation, JoueurId joueur, const Action& action) {
    const Objet& objet = operation.etat.objets[action.objet];
    const Mana mana = objet.manaProduit;
    const int energie = objet.energiePayeePourMana;
    const int racine = operation.engager(joueur, action.objet, false);
    if (mana != Mana::Nombre && operation.etat.joueurs[joueur].reserve[static_cast<int>(mana)] > 0) {
        operation.cause = racine;
        operation.annulerMana(joueur, action.objet, mana, energie);
    }
}

// la carte va sur la pile, puis le coût est payé (CR 601.2)
static void executerLancerSort(Operation& operation, JoueurId joueur, const Action& action) {
    const int lancer = operation.lancerSort(joueur, action.objet, action.x);
    operation.cause = lancer;
    operation.empiler(joueur, action.objet, action.x, action.cibles, action.mode);
    for (const Cible& cible : action.cibles) operation.cibler(joueur, action.objet, cible);

    const Cout cout = cout_effectif(operation.etat, joueur, action.objet);
    std::vector<int> depense = action.paiement;
    if (depense.empty()) {
        int manque = 0;
        payerCout(operation.etat.joueurs[joueur].reserve, cout, action.x, depense, manque);
    }
    if (cout.total(action.x) > 0) operation.payerMana(joueur, action.objet, depense);
    if (cout.energie > 0) operation.payerEnergie(joueur, action.objet, cout.energie);
}

static void empilerDansLOrdre(Operation& operation, const std::vector<int>& rangs);
static void joueurSuivantDeLaMiseEnPlace(Operation& operation);

// réponse au choix en attente ; ce qui dépend des règles est laissé à l'arbitre (événement choix_fait)
static void executerChoisir(Operation& operation, JoueurId joueur, const Action& action) {
    Etat& etat = operation.etat;
    const ChoixEnAttente choix = etat.choix;
    etat.choix.actif = false;
    etat.dernierChoix = action.choix;
    operation.cause = choix.cause;
    operation.cause = operation.choixFait(choix);

    switch (choix.genre) {
        case GenreChoix::Defausse:
            for (int objet : action.choix) operation.deplacer(joueur, objet, Zone::Cimetiere, "defausser");
            if (etat.etape == Etape::Nettoyage) terminerNettoyage(operation);
            break;
        case GenreChoix::Surveillance:
            for (int objet : action.choix) operation.mettreAuFond(joueur, objet);
            break;
        case GenreChoix::Ordre:
            empilerDansLOrdre(operation, action.choix);
            break;
        case GenreChoix::Fond:
            for (int objet : action.choix) operation.mettreAuFond(joueur, objet);
            joueurSuivantDeLaMiseEnPlace(operation);
            break;
        case GenreChoix::Cible:
        case GenreChoix::OuiNon:
        case GenreChoix::Mode:
        case GenreChoix::Legende:
            break;
    }
    if (!etat.choix.actif && !etat.miseEnPlace.active) etat.joueurAttendu = etat.joueurAvecPriorite;
}

static void joueurSuivantDeLaMiseEnPlace(Operation& operation) {
    Etat& etat = operation.etat;
    ++etat.miseEnPlace.decisions;
    if (etat.miseEnPlace.decisions >= etat.nbJoueurs()) {
        etat.miseEnPlace.active = false;
        commencerPartie(operation);
        return;
    }
    etat.miseEnPlace.decideur = (etat.miseEnPlace.decideur + 1) % etat.nbJoueurs();
    etat.joueurAttendu = etat.miseEnPlace.decideur;
}

static void executerGarderMain(Operation& operation, JoueurId joueur) {
    const int fond = operation.etat.miseEnPlace.mulligans[joueur];
    operation.cause = operation.garderMain(joueur, fond);
    if (fond > 0) {
        operation.demanderChoix(GenreChoix::Fond, joueur, operation.etat.joueurs[joueur].zone(Zone::Main), fond, fond, kAucunObjet);
        return;
    }
    joueurSuivantDeLaMiseEnPlace(operation);
}

static void executerDeclarerAttaquants(Operation& operation, JoueurId joueur, const Action& action) {
    operation.etat.declaration = Declaration::Aucune;
    const int declaration = operation.declarerAttaquants(joueur, action.liens);
    if (action.liens.empty()) {
        entrerEtape(operation, Etape::FinCombat, declaration);
        return;
    }
    operation.etat.donnerPriorite(operation.etat.joueurActif);
}

static void executerDeclarerBloqueurs(Operation& operation, JoueurId joueur, const Action& action) {
    operation.etat.declaration = Declaration::Aucune;
    operation.declarerBloqueurs(joueur, action.liens);
    operation.etat.donnerPriorite(operation.etat.joueurActif);
}

static void executerActiverCapacite(Operation& operation, JoueurId joueur, const Action& action) {
    const std::vector<Capacite> capacites = lireCapacites(*operation.etat.objets[action.objet].carte);
    const Capacite& capacite = capacites[action.capacite];
    const int racine = operation.activerCapacite(joueur, action.objet, action.capacite);
    operation.cause = racine;

    if (capacite.cout.engager) operation.engager(joueur, action.objet, true);
    std::vector<int> depense = action.paiement;
    if (depense.empty()) {
        int manque = 0;
        payerCout(operation.etat.joueurs[joueur].reserve, capacite.cout, action.x, depense, manque);
    }
    if (capacite.cout.total(action.x) > 0) operation.payerMana(joueur, action.objet, depense);
    if (capacite.cout.energie > 0) operation.payerEnergie(joueur, action.objet, capacite.cout.energie);
    if (capacite.genre == GenreCapacite::Loyaute) {
        operation.poserCompteur(action.objet, "loyaute", capacite.loyaute, action.objet);
        operation.etat.objets[action.objet].activeAuTour = operation.etat.tour;
    }
    operation.empilerCapacite(joueur, action.objet, action.capacite, action.cibles);
}

bool empilerLesDeclencheurs(Operation& operation) {
    Etat& etat = operation.etat;
    if (etat.declencheursEnAttente.empty() || etat.choix.actif) return false;

    for (int k = 0; k < etat.nbJoueurs(); ++k) {
        const JoueurId joueur = (etat.joueurActif + k) % etat.nbJoueurs();
        std::vector<int> rangs;
        const int nombre = etat.declencheursEnAttente.size();
        for (int i = 0; i < nombre; ++i) {
            if (etat.declencheursEnAttente[i].controleur == joueur) rangs.push_back(i);
        }
        if (rangs.empty()) continue;

        if (rangs.size() == 1) operation.empilerDeclencheur(rangs[0]);
        else operation.demanderChoix(GenreChoix::Ordre, joueur, rangs, rangs.size(), rangs.size(), kAucunObjet);
        return true;
    }
    return false;
}

// les déclencheurs choisis passent sur la pile dans l'ordre donné : le premier se résoudra en dernier
static void empilerDansLOrdre(Operation& operation, const std::vector<int>& rangs) {
    Etat& etat = operation.etat;
    std::vector<Declencheur> choisis;
    for (int rang : rangs) choisis.push_back(etat.declencheursEnAttente[rang]);

    std::vector<Declencheur> restants;
    const int nombre = etat.declencheursEnAttente.size();
    for (int i = 0; i < nombre; ++i) {
        bool pris = false;
        for (int rang : rangs) {
            if (rang == i) pris = true;
        }
        if (!pris) restants.push_back(etat.declencheursEnAttente[i]);
    }
    etat.declencheursEnAttente = restants;

    for (const Declencheur& declencheur : choisis) {
        etat.declencheursEnAttente.push_back(declencheur);
        operation.empilerDeclencheur(static_cast<int>(etat.declencheursEnAttente.size()) - 1);
    }
}

void commencerPartie(Operation& operation) {
    operation.etat.etape = Etape::Degagement;
    entrerEtape(operation, Etape::Degagement, -1);
    operation.cause = -1;
}

void executer(Operation& operation, JoueurId joueur, const Action& action) {
    operation.cause = -1;
    if (action.type != TypeAction::PasserPriorite) operation.etat.passesConsecutives = 0;
    switch (action.type) {
        case TypeAction::Piocher:
            operation.piocher(joueur);
            break;
        case TypeAction::Deplacer:
            operation.deplacer(joueur, action.objet, action.zone);
            break;
        case TypeAction::Engager:
            operation.engager(joueur, action.objet, true);
            break;
        case TypeAction::Degager:
            executerDegager(operation, joueur, action);
            break;
        case TypeAction::ChangerVie:
            operation.changerVie(action.cible, action.delta);
            break;
        case TypeAction::FinDuTour:
            entrerEtape(operation, Etape::Nettoyage, -1);
            break;
        case TypeAction::JouerTerrain:
            operation.jouerTerrain(joueur, action.objet);
            break;
        case TypeAction::PasserPriorite:
            executerPasserPriorite(operation, joueur);
            break;
        case TypeAction::DeclarerAttaquants:
            executerDeclarerAttaquants(operation, joueur, action);
            break;
        case TypeAction::DeclarerBloqueurs:
            executerDeclarerBloqueurs(operation, joueur, action);
            break;
        case TypeAction::RepartirDegats:
            operation.repartirDegats(joueur, action.objet, action.choix);
            break;
        case TypeAction::ActiverCapacite:
            executerActiverCapacite(operation, joueur, action);
            break;
        case TypeAction::Mulligan:
            operation.mulligan(joueur);
            break;
        case TypeAction::GarderMain:
            executerGarderMain(operation, joueur);
            break;
        case TypeAction::Piloter:
            operation.piloter(joueur, action.objet, action.choix);
            break;
        case TypeAction::Abandonner:
            operation.perdre(joueur, "abandon");
            break;
        case TypeAction::Choisir:
            executerChoisir(operation, joueur, action);
            break;
        case TypeAction::Surveiller:
            operation.surveiller(joueur, action.delta);
            break;
        case TypeAction::LancerSort:
            executerLancerSort(operation, joueur, action);
            break;
        case TypeAction::Empiler:
            operation.empiler(joueur, action.objet);
            break;
        case TypeAction::ActiverCapaciteMana:
            executerCapaciteMana(operation, joueur, action);
            break;
    }
    operation.cause = -1;
}

}
