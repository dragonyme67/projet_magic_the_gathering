#include "magic/Effets.hpp"

namespace magic {

Effets::Effets(Etat& e, Journal& j) : etat(e), journal(j) {}

int Effets::noter(const std::string& regle, const std::map<std::string, int>& parametres, const std::string& texte) {
    return journal.noter(regle, parametres, texte, cause);
}

ObjetId Effets::piocher(JoueurId joueur) {
    const ObjetId objet = etat.piocher(joueur);
    if (objet == kAucunObjet) return kAucunObjet;

    noter("piocher", {{"joueur", joueur}, {"objet", objet}}, etat.joueurs[joueur].nom + " pioche " + etat.objets[objet].carte->nomAffiche() + ".");
    return objet;
}

int Effets::deplacer(JoueurId joueur, ObjetId objet, Zone destination) {
    const Zone origine = etat.objets[objet].zone;
    etat.deplacer(objet, destination);
    return noter("deplacer", {{"joueur", joueur}, {"objet", objet}, {"origine", static_cast<int>(origine)}, {"arrivee", static_cast<int>(destination)}},
                 etat.joueurs[joueur].nom + " déplace " + etat.objets[objet].carte->nomAffiche() + " : " + nomZone(origine) + " → " + nomZone(destination) + ".");
}

int Effets::jouerTerrain(JoueurId joueur, ObjetId objet) {
    etat.deplacer(objet, Zone::ChampDeBataille);
    ++etat.joueurs[joueur].terrainsJoues;
    return noter("jouer_terrain", {{"joueur", joueur}, {"objet", objet}}, etat.joueurs[joueur].nom + " joue " + etat.objets[objet].carte->nomAffiche() + ".");
}

int Effets::engager(JoueurId joueur, ObjetId objet, bool engage) {
    etat.engager(objet, engage);
    const std::string verbe = engage ? " engage " : " dégage ";
    return noter("engager", {{"joueur", joueur}, {"objet", objet}, {"engage", engage ? 1 : 0}}, etat.joueurs[joueur].nom + verbe + etat.objets[objet].carte->nomAffiche() + ".");
}

int Effets::produireMana(JoueurId joueur, ObjetId source, Mana mana) {
    etat.ajouterMana(joueur, mana, 1);
    return noter("produire_mana", {{"joueur", joueur}, {"objet", source}, {"mana", static_cast<int>(mana)}},
                 etat.joueurs[joueur].nom + " ajoute {" + symboleMana(mana) + "} à sa réserve.");
}

int Effets::changerVie(JoueurId cible, int delta) {
    etat.changerVie(cible, delta);
    const Joueur& joueur = etat.joueurs[cible];
    std::string texte = joueur.nom;
    if (delta >= 0) texte += " gagne " + std::to_string(delta);
    else texte += " perd " + std::to_string(-delta);
    texte += " points de vie (" + std::to_string(joueur.vie) + ").";
    return noter("changer_vie", {{"cible", cible}, {"variation", delta}, {"vie", joueur.vie}}, texte);
}

void Effets::viderReserves() {
    for (JoueurId id = 0; id < etat.nbJoueurs(); ++id) {
        const int perdu = etat.viderReserve(id);
        if (perdu > 0) {
            noter("vider_reserve", {{"joueur", id}, {"mana", perdu}},
                  "La réserve de " + etat.joueurs[id].nom + " se vide (" + std::to_string(perdu) + " mana perdu).");
        }
    }
}

int Effets::degager(JoueurId joueur) {
    const int degagees = etat.degagerTout(joueur);
    if (degagees == 0) return -1;
    return noter("degagement", {{"joueur", joueur}, {"cartes", degagees}}, etat.joueurs[joueur].nom + " dégage " + std::to_string(degagees) + " carte(s).");
}

int Effets::changerPhase(JoueurId joueur, Phase vers) {
    const Phase depuis = etat.phase;
    etat.phase = vers;
    return noter("fin_de_phase", {{"joueur", joueur}, {"depuis", static_cast<int>(depuis)}, {"vers", static_cast<int>(vers)}},
                 etat.joueurs[joueur].nom + " passe de la phase " + nomPhase(depuis) + " à la phase " + nomPhase(vers) + ".");
}

int Effets::finDuTour(JoueurId joueur) {
    const std::string sortant = etat.joueurs[joueur].nom;
    etat.finDuTour();
    return noter("fin_du_tour", {{"joueur", joueur}, {"tour", etat.tour}, {"joueurActif", etat.joueurActif}},
                 "Fin du tour de " + sortant + ". Tour " + std::to_string(etat.tour) + " : " + etat.joueurs[etat.joueurActif].nom + " joue.");
}

}
