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

static void entrerEtape(Effets& fx, Etape etape, int cause);

// à deux joueurs : l'adversaire du joueur actif
static JoueurId defenseur(const Etat& etat) {
    return (etat.joueurActif + 1) % etat.nbJoueurs();
}

static void terminerNettoyage(Effets& fx) {
    const int fin = fx.finDuTour(fx.etat.joueurActif);
    entrerEtape(fx, Etape::Degagement, fin);
}

// défausse jusqu'à la taille de main maximale (au choix du joueur), puis fin du tour
static void nettoyer(Effets& fx) {
    fx.retirerDegats();
    fx.retirerEffetsDeFinDeTour();
    const JoueurId actif = fx.etat.joueurActif;
    const std::vector<ObjetId>& main = fx.etat.joueurs[actif].zone(Zone::Main);
    const int exces = static_cast<int>(main.size()) - kTailleDeMain;
    if (exces > 0) {
        fx.demanderChoix(GenreChoix::Defausse, actif, main, exces, exces, kAucunObjet);
        return;
    }
    terminerNettoyage(fx);
}

// Actions de tour de l'étape, puis enchaînement des étapes où personne ne reçoit la priorité
static void entrerEtape(Effets& fx, Etape etape, int cause) {
    fx.cause = cause;
    const int debut = fx.entrerEtape(etape);
    fx.cause = debut;
    fx.viderReserves();

    const JoueurId actif = fx.etat.joueurActif;
    fx.etat.passesConsecutives = 0;
    fx.etat.donnerPriorite(actif);
    switch (etape) {
        case Etape::Degagement:
            fx.degager(actif);
            entrerEtape(fx, Etape::Entretien, debut);
            break;
        case Etape::Pioche:
            if (fx.etat.tour == 1) fx.sauterPioche(actif);
            else fx.piocher(actif);
            break;
        case Etape::Attaquants:
            if (existe_attaquant_possible(fx.etat, actif)) {
                fx.etat.declaration = Declaration::Attaquants;
                fx.etat.joueurAttendu = actif;
            } else {
                entrerEtape(fx, Etape::FinCombat, debut);
            }
            break;
        case Etape::Bloqueurs:
            if (existe_bloqueur_possible(fx.etat, defenseur(fx.etat))) {
                fx.etat.declaration = Declaration::Bloqueurs;
                fx.etat.joueurAttendu = defenseur(fx.etat);
            }
            break;
        case Etape::Principale2:
            fx.etat.combat = Combat();
            break;
        case Etape::Nettoyage:
            nettoyer(fx);
            break;
        default:
            break;
    }
}

// priorité au joueur suivant ; quand tous ont passé : résolution du sommet de la pile, sinon étape suivante
static void executerPasserPriorite(Effets& fx, JoueurId joueur) {
    Etat& etat = fx.etat;
    const int passe = fx.passerPriorite(joueur);
    fx.cause = passe;

    if (etat.passesConsecutives < etat.nbJoueurs()) {
        etat.donnerPriorite((joueur + 1) % etat.nbJoueurs());
        return;
    }

    etat.passesConsecutives = 0;
    if (!etat.pile.empty()) {
        fx.resoudreSommet();
        etat.donnerPriorite(etat.joueurActif);
        return;
    }
    const int fin = fx.finEtape(etat.joueurActif);
    entrerEtape(fx, etapeSuivante(etat), fin);
}

static void executerCapaciteMana(Effets& fx, JoueurId joueur, const Action& action) {
    std::vector<Capacite> capacitesDeMana;
    for (const Capacite& capacite : lireCapacites(*fx.etat.objets[action.objet].carte)) {
        if (capacite.genre == GenreCapacite::Mana) capacitesDeMana.push_back(capacite);
    }
    const Capacite& capacite = capacitesDeMana[action.capacite];
    const std::vector<Mana> possibles = capacite.mana();
    const Mana mana = action.mana == Mana::Nombre ? possibles[0] : action.mana;

    const int racine = capacite.cout.engager ? fx.engager(joueur, action.objet, true) : -1;
    fx.cause = racine;
    if (capacite.cout.energie > 0) fx.payerEnergie(joueur, action.objet, capacite.cout.energie);
    fx.produireMana(joueur, action.objet, mana);
}

// la carte va sur la pile, puis le coût est payé (CR 601.2)
static void executerLancerSort(Effets& fx, JoueurId joueur, const Action& action) {
    const int lancer = fx.lancerSort(joueur, action.objet, action.x);
    fx.cause = lancer;
    fx.empiler(joueur, action.objet, action.x, action.cibles, action.mode);
    for (const Cible& cible : action.cibles) fx.cibler(joueur, action.objet, cible);

    const Cout cout = cout_effectif(fx.etat, joueur, action.objet);
    std::vector<int> depense = action.paiement;
    if (depense.empty()) {
        int manque = 0;
        payerCout(fx.etat.joueurs[joueur].reserve, cout, action.x, depense, manque);
    }
    if (cout.total(action.x) > 0) fx.payerMana(joueur, action.objet, depense);
    if (cout.energie > 0) fx.payerEnergie(joueur, action.objet, cout.energie);
}

static void empilerDansLOrdre(Effets& fx, const std::vector<int>& rangs);
static void joueurSuivantDeLaMiseEnPlace(Effets& fx);

// réponse au choix en attente ; ce qui dépend des règles est laissé à l'arbitre (événement choix_fait)
static void executerChoisir(Effets& fx, JoueurId joueur, const Action& action) {
    Etat& etat = fx.etat;
    const ChoixEnAttente choix = etat.choix;
    etat.choix.actif = false;
    etat.dernierChoix = action.choix;
    fx.cause = choix.cause;
    fx.cause = fx.choixFait(choix);

    switch (choix.genre) {
        case GenreChoix::Defausse:
            for (int objet : action.choix) fx.deplacer(joueur, objet, Zone::Cimetiere, "defausser");
            if (etat.etape == Etape::Nettoyage) terminerNettoyage(fx);
            break;
        case GenreChoix::Surveillance:
            for (int objet : action.choix) fx.mettreAuFond(joueur, objet);
            break;
        case GenreChoix::Ordre:
            empilerDansLOrdre(fx, action.choix);
            break;
        case GenreChoix::Fond:
            for (int objet : action.choix) fx.mettreAuFond(joueur, objet);
            joueurSuivantDeLaMiseEnPlace(fx);
            break;
        case GenreChoix::OuiNon:
        case GenreChoix::Mode:
        case GenreChoix::Legende:
            break;
    }
    if (!etat.choix.actif && !etat.miseEnPlace.active) etat.joueurAttendu = etat.joueurAvecPriorite;
}

static void joueurSuivantDeLaMiseEnPlace(Effets& fx) {
    Etat& etat = fx.etat;
    ++etat.miseEnPlace.decisions;
    if (etat.miseEnPlace.decisions >= etat.nbJoueurs()) {
        etat.miseEnPlace.active = false;
        commencerPartie(fx);
        return;
    }
    etat.miseEnPlace.decideur = (etat.miseEnPlace.decideur + 1) % etat.nbJoueurs();
    etat.joueurAttendu = etat.miseEnPlace.decideur;
}

static void executerGarderMain(Effets& fx, JoueurId joueur) {
    const int fond = fx.etat.miseEnPlace.mulligans[joueur];
    fx.cause = fx.garderMain(joueur, fond);
    if (fond > 0) {
        fx.demanderChoix(GenreChoix::Fond, joueur, fx.etat.joueurs[joueur].zone(Zone::Main), fond, fond, kAucunObjet);
        return;
    }
    joueurSuivantDeLaMiseEnPlace(fx);
}

static void executerDeclarerAttaquants(Effets& fx, JoueurId joueur, const Action& action) {
    fx.etat.declaration = Declaration::Aucune;
    const int declaration = fx.declarerAttaquants(joueur, action.liens);
    if (action.liens.empty()) {
        entrerEtape(fx, Etape::FinCombat, declaration);
        return;
    }
    fx.etat.donnerPriorite(fx.etat.joueurActif);
}

static void executerDeclarerBloqueurs(Effets& fx, JoueurId joueur, const Action& action) {
    fx.etat.declaration = Declaration::Aucune;
    fx.declarerBloqueurs(joueur, action.liens);
    fx.etat.donnerPriorite(fx.etat.joueurActif);
}

static void executerActiverCapacite(Effets& fx, JoueurId joueur, const Action& action) {
    const std::vector<Capacite> capacites = lireCapacites(*fx.etat.objets[action.objet].carte);
    const Capacite& capacite = capacites[action.capacite];
    const int racine = fx.activerCapacite(joueur, action.objet, action.capacite);
    fx.cause = racine;

    if (capacite.cout.engager) fx.engager(joueur, action.objet, true);
    std::vector<int> depense = action.paiement;
    if (depense.empty()) {
        int manque = 0;
        payerCout(fx.etat.joueurs[joueur].reserve, capacite.cout, action.x, depense, manque);
    }
    if (capacite.cout.total(action.x) > 0) fx.payerMana(joueur, action.objet, depense);
    if (capacite.cout.energie > 0) fx.payerEnergie(joueur, action.objet, capacite.cout.energie);
    if (capacite.genre == GenreCapacite::Loyaute) {
        fx.poserCompteur(action.objet, "loyaute", capacite.loyaute, action.objet);
        fx.etat.objets[action.objet].activeAuTour = fx.etat.tour;
    }
    fx.empilerCapacite(joueur, action.objet, action.capacite, action.cibles);
}

bool empilerLesDeclencheurs(Effets& fx) {
    Etat& etat = fx.etat;
    if (etat.declencheursEnAttente.empty() || etat.choix.actif) return false;

    for (int k = 0; k < etat.nbJoueurs(); ++k) {
        const JoueurId joueur = (etat.joueurActif + k) % etat.nbJoueurs();
        std::vector<int> rangs;
        const int nombre = etat.declencheursEnAttente.size();
        for (int i = 0; i < nombre; ++i) {
            if (etat.declencheursEnAttente[i].controleur == joueur) rangs.push_back(i);
        }
        if (rangs.empty()) continue;

        if (rangs.size() == 1) fx.empilerDeclencheur(rangs[0]);
        else fx.demanderChoix(GenreChoix::Ordre, joueur, rangs, rangs.size(), rangs.size(), kAucunObjet);
        return true;
    }
    return false;
}

// les déclencheurs choisis passent sur la pile dans l'ordre donné : le premier se résoudra en dernier
static void empilerDansLOrdre(Effets& fx, const std::vector<int>& rangs) {
    Etat& etat = fx.etat;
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
        fx.empilerDeclencheur(static_cast<int>(etat.declencheursEnAttente.size()) - 1);
    }
}

void commencerPartie(Effets& fx) {
    fx.etat.etape = Etape::Degagement;
    entrerEtape(fx, Etape::Degagement, -1);
    fx.cause = -1;
}

void executer(Effets& fx, JoueurId joueur, const Action& action) {
    fx.cause = -1;
    if (action.type != TypeAction::PasserPriorite) fx.etat.passesConsecutives = 0;
    switch (action.type) {
        case TypeAction::Piocher:
            fx.piocher(joueur);
            break;
        case TypeAction::Deplacer:
            fx.deplacer(joueur, action.objet, action.zone);
            break;
        case TypeAction::Engager:
            fx.engager(joueur, action.objet, true);
            break;
        case TypeAction::Degager:
            fx.engager(joueur, action.objet, false);
            break;
        case TypeAction::ChangerVie:
            fx.changerVie(action.cible, action.delta);
            break;
        case TypeAction::FinDuTour:
            entrerEtape(fx, Etape::Nettoyage, -1);
            break;
        case TypeAction::JouerTerrain:
            fx.jouerTerrain(joueur, action.objet);
            break;
        case TypeAction::PasserPriorite:
            executerPasserPriorite(fx, joueur);
            break;
        case TypeAction::DeclarerAttaquants:
            executerDeclarerAttaquants(fx, joueur, action);
            break;
        case TypeAction::DeclarerBloqueurs:
            executerDeclarerBloqueurs(fx, joueur, action);
            break;
        case TypeAction::RepartirDegats:
            fx.repartirDegats(joueur, action.objet, action.choix);
            break;
        case TypeAction::ActiverCapacite:
            executerActiverCapacite(fx, joueur, action);
            break;
        case TypeAction::Mulligan:
            fx.mulligan(joueur);
            break;
        case TypeAction::GarderMain:
            executerGarderMain(fx, joueur);
            break;
        case TypeAction::Piloter:
            fx.piloter(joueur, action.objet, action.choix);
            break;
        case TypeAction::Abandonner:
            fx.perdre(joueur, "abandon");
            break;
        case TypeAction::Choisir:
            executerChoisir(fx, joueur, action);
            break;
        case TypeAction::Surveiller:
            fx.surveiller(joueur, action.delta);
            break;
        case TypeAction::LancerSort:
            executerLancerSort(fx, joueur, action);
            break;
        case TypeAction::Empiler:
            fx.empiler(joueur, action.objet);
            break;
        case TypeAction::ActiverCapaciteMana:
            executerCapaciteMana(fx, joueur, action);
            break;
    }
    fx.cause = -1;
}

}
