#include "magic/Executeur.hpp"

namespace magic {

static void executerCapaciteMana(Effets& fx, JoueurId joueur, const Action& action) {
    const std::vector<Mana> possibles = fx.etat.objets[action.objet].carte->manaProductible();
    const Mana mana = action.mana == Mana::Nombre ? possibles[0] : action.mana;

    const int cause = fx.engager(joueur, action.objet, true);
    fx.cause = cause;
    fx.produireMana(joueur, action.objet, mana);
}

static void executerFinDuTour(Effets& fx, JoueurId joueur) {
    const int fin = fx.finDuTour(joueur);
    fx.cause = fin;
    fx.viderReserves();
    const JoueurId suivant = fx.etat.joueurActif;
    fx.degager(suivant);
    fx.piocher(suivant);
}

static void executerFinDePhase(Effets& fx, JoueurId joueur) {
    const Phase avant = fx.etat.phase;
    if (avant == Phase::Principale2) {
        executerFinDuTour(fx, joueur);
        return;
    }
    const Phase vers = avant == Phase::Principale1 ? Phase::Attaquants : Phase::Principale2;
    fx.cause = fx.changerPhase(joueur, vers);
    fx.viderReserves();
}

void executer(Effets& fx, JoueurId joueur, const Action& action) {
    fx.cause = -1;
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
            executerFinDuTour(fx, joueur);
            break;
        case TypeAction::JouerTerrain:
            fx.jouerTerrain(joueur, action.objet);
            break;
        case TypeAction::FinDePhase:
            executerFinDePhase(fx, joueur);
            break;
        case TypeAction::ActiverCapaciteMana:
            executerCapaciteMana(fx, joueur, action);
            break;
    }
    fx.cause = -1;
}

}
