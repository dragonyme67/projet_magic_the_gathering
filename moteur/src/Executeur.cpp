#include "magic/Executeur.hpp"

namespace magic
{

    static ObjetId piocherEtNoter(Etat &etat, Journal &journal, JoueurId joueur, int cause)
    {
        const ObjetId objet = etat.piocher(joueur);
        if (objet == kAucunObjet)
            return kAucunObjet;

        journal.noter("piocher", {{"joueur", joueur}, {"objet", objet}}, etat.joueurs[joueur].nom + " pioche " + etat.objets[objet].carte->nomAffiche() + ".", cause);
        return objet;
    }

    static std::string executerPiocher(Etat &etat, Journal &journal, JoueurId joueur)
    {
        if (piocherEtNoter(etat, journal, joueur, -1) == kAucunObjet)
            return "La bibliothèque est vide.";
        return "";
    }

    static std::string executerDeplacer(Etat &etat, Journal &journal, JoueurId joueur, const Action &action)
    {
        if (!etat.objetValide(action.objet))
            return "Carte inconnue.";
        if (action.zone == Zone::Nombre)
            return "Zone inconnue.";

        const Objet &objet = etat.objets[action.objet];
        const Zone origine = objet.zone;
        etat.deplacer(action.objet, action.zone);
        journal.noter("deplacer", {{"joueur", joueur}, {"objet", action.objet}, {"origine", static_cast<int>(origine)}, {"arrivee", static_cast<int>(action.zone)}}, etat.joueurs[joueur].nom + " déplace " + objet.carte->nomAffiche() + " : " + nomZone(origine) + " → " + nomZone(action.zone) + ".");
        return "";
    }

    static std::string executerEngager(Etat &etat, Journal &journal, JoueurId joueur, const Action &action, bool engage)
    {
        if (!etat.objetValide(action.objet))
            return "Carte inconnue.";

        etat.engager(action.objet, engage);
        const std::string verbe = engage ? " engage " : " dégage ";
        const int cause = journal.noter("engager", {{"joueur", joueur}, {"objet", action.objet}, {"engage", engage ? 1 : 0}}, etat.joueurs[joueur].nom + verbe + etat.objets[action.objet].carte->nomAffiche() + ".");

        const std::vector<Mana> possibles = etat.objets[action.objet].carte->manaProductible();
        if (engage && etat.objets[action.objet].carte->estTerrain() && !possibles.empty())
        {
            const Mana mana = action.mana == Mana::Nombre ? possibles[0] : action.mana;
            etat.ajouterMana(joueur, mana, 1);
            journal.noter("produire_mana", {{"joueur", joueur}, {"objet", action.objet}, {"mana", static_cast<int>(mana)}},
                          etat.joueurs[joueur].nom + " ajoute {" + symboleMana(mana) + "} à sa réserve.", cause);
        }
        return "";
    }

    static void viderReserves(Etat &etat, Journal &journal, int cause)
    {
        for (JoueurId id = 0; id < etat.nbJoueurs(); ++id)
        {
            const int perdu = etat.viderReserve(id);
            if (perdu > 0)
            {
                journal.noter("vider_reserve", {{"joueur", id}, {"mana", perdu}},
                              "La réserve de " + etat.joueurs[id].nom + " se vide (" + std::to_string(perdu) + " mana perdu).", cause);
            }
        }
    }

    static std::string executerChangerVie(Etat &etat, Journal &journal, const Action &action)
    {
        if (!etat.joueurValide(action.cible))
            return "Joueur inconnu.";

        etat.changerVie(action.cible, action.delta);
        const Joueur &cible = etat.joueurs[action.cible];
        std::string texte = cible.nom;
        if (action.delta >= 0)
            texte += " gagne " + std::to_string(action.delta);
        else
            texte += " perd " + std::to_string(-action.delta);
        texte += " points de vie (" + std::to_string(cible.vie) + ").";
        journal.noter("changer_vie", {{"cible", action.cible}, {"variation", action.delta}, {"vie", cible.vie}}, texte);
        return "";
    }

    static std::string executerJouerTerrain(Etat &etat, Journal &journal, JoueurId joueur, const Action &action)
    {
        if (!etat.objetValide(action.objet))
            return "Carte inconnue.";

        etat.deplacer(action.objet, Zone::ChampDeBataille);
        ++etat.joueurs[joueur].terrainsJoues;
        journal.noter("jouer_terrain", {{"joueur", joueur}, {"objet", action.objet}},
                      etat.joueurs[joueur].nom + " joue " + etat.objets[action.objet].carte->nomAffiche() + ".");
        return "";
    }

    static std::string executerFinDuTour(Etat &etat, Journal &journal, JoueurId joueur)
    {
        const std::string sortant = etat.joueurs[joueur].nom;
        etat.finDuTour();
        const int fin = journal.noter("fin_du_tour", {{"joueur", joueur}, {"tour", etat.tour}, {"joueurActif", etat.joueurActif}},
                                      "Fin du tour de " + sortant + ". Tour " + std::to_string(etat.tour) + " : " +
                                          etat.joueurs[etat.joueurActif].nom + " joue.");
        viderReserves(etat, journal, fin);
        const JoueurId suivant = etat.joueurActif;
        const int degagees = etat.degagerTout(suivant);
        if (degagees > 0)
        {
            journal.noter("degagement", {{"joueur", suivant}, {"cartes", degagees}},
                          etat.joueurs[suivant].nom + " dégage " + std::to_string(degagees) + " carte(s).", fin);
        }
        piocherEtNoter(etat, journal, suivant, fin);
        return "";
    }

    static std::string executerFinDePhase(Etat &etat, Journal &journal, JoueurId joueur)
    {
        const Phase avant = etat.phase;
        switch (avant)
        {
        case Phase::Principale1:
            etat.phase = Phase::Attaquants;
            break;
        case Phase::Attaquants:
            etat.phase = Phase::Principale2;
            break;
        case Phase::Principale2:
            return executerFinDuTour(etat, journal, joueur);
        case Phase::Debut:
        case Phase::Bloqueurs:
        case Phase::Degats:
        case Phase::Fin:
            return "Cette phase ne se termine pas par cette action.";
        }
        const int fin = journal.noter("fin_de_phase", {{"joueur", joueur}, {"depuis", static_cast<int>(avant)}, {"vers", static_cast<int>(etat.phase)}},
                      etat.joueurs[joueur].nom + " passe de la phase " + nomPhase(avant) + " à la phase " + nomPhase(etat.phase) + ".");
        viderReserves(etat, journal, fin);
        return "";
    }

    std::string executer(Etat &etat, Journal &journal, JoueurId joueur, const Action &action)
    {
        switch (action.type)
        {
        case TypeAction::Piocher:
            return executerPiocher(etat, journal, joueur);
        case TypeAction::Deplacer:
            return executerDeplacer(etat, journal, joueur, action);
        case TypeAction::Engager:
            return executerEngager(etat, journal, joueur, action, true);
        case TypeAction::Degager:
            return executerEngager(etat, journal, joueur, action, false);
        case TypeAction::ChangerVie:
            return executerChangerVie(etat, journal, action);
        case TypeAction::FinDuTour:
            return executerFinDuTour(etat, journal, joueur);
        case TypeAction::JouerTerrain:
            return executerJouerTerrain(etat, journal, joueur, action);
        case TypeAction::FinDePhase:
            return executerFinDePhase(etat, journal, joueur);
        }
        return "Action inconnue.";
    }

}
