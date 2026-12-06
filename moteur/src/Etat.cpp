#include "magic/Etat.hpp"

#include <utility>

namespace magic {

const char* nomZone(Zone zone) {
    switch (zone) {
        case Zone::Bibliotheque:    return "bibliothèque";
        case Zone::Main:            return "main";
        case Zone::ChampDeBataille: return "champ de bataille";
        case Zone::Cimetiere:       return "cimetière";
        case Zone::Exil:            return "exil";
        case Zone::Nombre:          break;
    }
    return "?";
}

const char* nomPhase(Phase phase) {
    switch (phase) {
        case Phase::Debut:       return "de début de tour";
        case Phase::Principale1: return "principale 1";
        case Phase::Attaquants:  return "des attaquants";
        case Phase::Bloqueurs:   return "des bloqueurs";
        case Phase::Degats:      return "des dégâts";
        case Phase::Principale2: return "principale 2";
        case Phase::Fin:         return "de fin de tour";
    }
    return "?";
}


ObjetId Etat::creerObjet(std::shared_ptr<const Carte> carte, JoueurId proprietaire, Zone zone) {
    Joueur& joueur = joueurs.at(proprietaire);

    Objet objet;
    objet.id = nbObjets();
    objet.carte = std::move(carte);
    objet.proprietaire = proprietaire;
    objet.zone = zone;
    objets.push_back(objet);

    joueur.zone(zone).push_back(objet.id);
    return objet.id;
}

void Etat::deplacer(ObjetId id, Zone destination) {
    Objet& objet = objets.at(id);
    Joueur& proprietaire = joueurs.at(objet.proprietaire);

    std::vector<ObjetId>& origine = proprietaire.zone(objet.zone);
    const int taille = origine.size();
    for (int i = 0; i < taille; ++i) {
        if (origine[i] == id) {
            origine.erase(origine.begin() + i);
            break;
        }
    }

    proprietaire.zone(destination).push_back(id);
    objet.zone = destination;
    objet.engage = false;  // changer de zone dégage
}

ObjetId Etat::piocher(JoueurId joueur) {
    std::vector<ObjetId>& bibliotheque = joueurs.at(joueur).zone(Zone::Bibliotheque);
    if (bibliotheque.empty()) return kAucunObjet;

    const ObjetId id = bibliotheque.back();
    deplacer(id, Zone::Main);
    return id;
}

void Etat::engager(ObjetId id, bool engage) {
    objets.at(id).engage = engage;
}

void Etat::changerVie(JoueurId joueur, int delta) {
    joueurs.at(joueur).vie += delta;
}

void Etat::finDuTour() {
    joueurActif = (joueurActif + 1) % nbJoueurs();
    joueurAttendu = joueurActif;
    for (Joueur& joueur : joueurs) 
        joueur.terrainsJoues = 0;
    phase = Phase::Principale1;
    ++tour;
}

int Etat::degagerTout(JoueurId joueur) {
    int degagees = 0;
    for (ObjetId id : joueurs.at(joueur).zone(Zone::ChampDeBataille)) {
        if (objets[id].engage) {
            objets[id].engage = false;
            ++degagees;
        }
    }
    return degagees;
}

void Etat::ajouterMana(JoueurId joueur, Mana mana, int quantite) {
    joueurs.at(joueur).reserve.at(static_cast<int>(mana)) += quantite;
}

int Etat::viderReserve(JoueurId joueur) {
    int perdu = 0;
    for (int& quantite : joueurs.at(joueur).reserve) {
        perdu += quantite;
        quantite = 0;
    }
    return perdu;
}


}
