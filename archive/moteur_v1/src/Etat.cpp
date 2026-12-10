#include "magic/Etat.hpp"

#include <cstdlib>
#include <utility>

namespace magic {

const char* nomZone(Zone zone) {
    switch (zone) {
        case Zone::Bibliotheque:    return "bibliothèque";
        case Zone::Main:            return "main";
        case Zone::ChampDeBataille: return "champ de bataille";
        case Zone::Cimetiere:       return "cimetière";
        case Zone::Exil:            return "exil";
        case Zone::Pile:            return "pile";
        case Zone::Disparu:         return "hors du jeu";
        case Zone::Nombre:          break;
    }
    return "?";
}

const char* nomPhase(Phase phase) {
    switch (phase) {
        case Phase::Debut:       return "de début de tour";
        case Phase::Principale1: return "principale 1";
        case Phase::Combat:      return "de combat";
        case Phase::Principale2: return "principale 2";
        case Phase::Fin:         return "de fin de tour";
    }
    return "?";
}

const char* nomEtape(Etape etape) {
    switch (etape) {
        case Etape::Degagement:       return "dégagement";
        case Etape::Entretien:        return "entretien";
        case Etape::Pioche:           return "pioche";
        case Etape::Principale1:      return "principale 1";
        case Etape::DebutCombat:      return "début du combat";
        case Etape::Attaquants:       return "déclaration des attaquants";
        case Etape::Bloqueurs:        return "déclaration des bloqueurs";
        case Etape::DegatsInitiative: return "dégâts de combat (initiative)";
        case Etape::Degats:           return "dégâts de combat";
        case Etape::FinCombat:        return "fin du combat";
        case Etape::Principale2:      return "principale 2";
        case Etape::Fin:              return "fin du tour";
        case Etape::Nettoyage:        return "nettoyage";
    }
    return "?";
}

Phase phaseDe(Etape etape) {
    switch (etape) {
        case Etape::Degagement:
        case Etape::Entretien:
        case Etape::Pioche:
            return Phase::Debut;
        case Etape::Principale1:
            return Phase::Principale1;
        case Etape::DebutCombat:
        case Etape::Attaquants:
        case Etape::Bloqueurs:
        case Etape::DegatsInitiative:
        case Etape::Degats:
        case Etape::FinCombat:
            return Phase::Combat;
        case Etape::Principale2:
            return Phase::Principale2;
        case Etape::Fin:
        case Etape::Nettoyage:
            return Phase::Fin;
    }
    return Phase::Debut;
}

// efface les effets qui visent l'objet ou qui durent tant qu'il est en jeu
int Etat::tirer(int max) {
    return std::rand() % max;
}

void Etat::melanger(std::vector<ObjetId>& cartes) {
    const int taille = cartes.size();
    for (int i = taille - 1; i > 0; --i) {
        const int j = tirer(i + 1);
        const ObjetId temporaire = cartes[i];
        cartes[i] = cartes[j];
        cartes[j] = temporaire;
    }
}

void Etat::retirerEffets(ObjetId id) {
    std::vector<EffetContinu> restants;
    for (const EffetContinu& effet : effets) {
        const bool vise = effet.portee == PorteeEffet::Objet && effet.cible == id;
        const bool duree = effet.duree == DureeEffet::TantQueSource && effet.source == id;
        if (!vise && !duree) restants.push_back(effet);
    }
    effets = restants;
}

void Etat::donnerPriorite(JoueurId joueur) {
    joueurAvecPriorite = joueur;
    joueurAttendu = joueur;
}

ObjetId Etat::creerObjet(std::shared_ptr<const Carte> carte, JoueurId proprietaire, Zone zone) {
    Joueur& joueur = joueurs.at(proprietaire);

    Objet objet;
    objet.id = nbObjets();
    objet.carte = std::move(carte);
    objet.proprietaire = proprietaire;
    objet.controleur = proprietaire;
    objet.zone = zone;
    objets.push_back(objet);

    joueur.zone(zone).push_back(objet.id);
    return objet.id;
}

void Etat::deplacer(ObjetId id, Zone destination) {
    Objet& objet = objets.at(id);
    Joueur& proprietaire = joueurs.at(objet.proprietaire);
    const bool quitteLeChamp = objet.zone == Zone::ChampDeBataille && destination != Zone::ChampDeBataille;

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
    objet.manaProduit = Mana::Nombre;
    objet.energiePayeePourMana = 0;
    if (quitteLeChamp) {
        objet.degats = 0;
        objet.sourcesDeDegats.clear();
        objet.compteurs.clear();
        objet.attacheA = kAucunObjet;
        retirerEffets(id);
    }
    if (destination == Zone::ChampDeBataille) {
        objet.controleur = objet.proprietaire;
        objet.entreEnJeuAuTour = tour;
    }
}

ObjetId Etat::piocher(JoueurId joueur) {
    std::vector<ObjetId>& bibliotheque = joueurs.at(joueur).zone(Zone::Bibliotheque);
    if (bibliotheque.empty()) return kAucunObjet;

    const ObjetId id = bibliotheque.back();
    deplacer(id, Zone::Main);
    return id;
}

void Etat::mettreAuFond(ObjetId id) {
    Objet& objet = objets.at(id);
    deplacer(id, Zone::Bibliotheque);
    std::vector<ObjetId>& bibliotheque = joueurs.at(objet.proprietaire).zone(Zone::Bibliotheque);
    bibliotheque.pop_back();
    bibliotheque.insert(bibliotheque.begin(), id);
}

void Etat::engager(ObjetId id, bool engage) {
    Objet& objet = objets.at(id);
    objet.engage = engage;
    if (!engage) {
        objet.manaProduit = Mana::Nombre;
        objet.energiePayeePourMana = 0;
    }
}

void Etat::changerVie(JoueurId joueur, int delta) {
    joueurs.at(joueur).vie += delta;
}

void Etat::finDuTour() {
    joueurActif = (joueurActif + 1) % nbJoueurs();
    joueurAttendu = joueurActif;
    for (Joueur& joueur : joueurs) 
        joueur.terrainsJoues = 0;
    etape = Etape::Degagement;
    combat = Combat();
    declaration = Declaration::Aucune;
    ++tour;
}

int Etat::degagerTout(JoueurId joueur) {
    int degagees = 0;
    for (ObjetId id : joueurs.at(joueur).zone(Zone::ChampDeBataille)) {
        if (objets[id].engage) {
            objets[id].engage = false;
            objets[id].manaProduit = Mana::Nombre;
            objets[id].energiePayeePourMana = 0;
            ++degagees;
        }
    }
    return degagees;
}

void Etat::ajouterMana(JoueurId joueur, Mana mana, int quantite) {
    joueurs.at(joueur).reserve.at(static_cast<int>(mana)) += quantite;
}

void Etat::retirerMana(JoueurId joueur, const std::vector<int>& depense) {
    for (int i = 0; i < kNbMana; ++i) joueurs.at(joueur).reserve.at(i) -= depense.at(i);
}

int Etat::viderReserve(JoueurId joueur) {
    int perdu = 0;
    for (int& quantite : joueurs.at(joueur).reserve) {
        perdu += quantite;
        quantite = 0;
    }
    for (Objet& objet : objets) {
        if (objet.controleur == joueur) {
            objet.manaProduit = Mana::Nombre;
            objet.energiePayeePourMana = 0;
        }
    }
    return perdu;
}


}
