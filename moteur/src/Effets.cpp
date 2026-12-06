#include "magic/Effets.hpp"

#include "magic/Explicateur.hpp"

namespace magic {

Effets::Effets(Etat& e, Journal& j) : etat(e), journal(j) {}

static const char* const kRegles[] = {
    "mise_en_place", "piocher", "deplacer", "jouer_terrain", "engager", "produire_mana",
    "changer_vie", "vider_reserve", "degagement", "fin_d_etape", "debut_etape", "pioche_sautee", "defausser", "fin_du_tour",
};

std::vector<std::string> Effets::regles() {
    std::vector<std::string> noms;
    for (const char* nom : kRegles) noms.push_back(nom);
    return noms;
}

int Effets::noter(const std::string& type, const std::string& regle, const std::map<std::string, int>& parametres, const std::string& source) {
    Evenement evenement;
    evenement.cause = cause;
    evenement.source = source;
    evenement.type = type;
    evenement.regle = regle;
    evenement.parametres = parametres;
    evenement.cr = Explicateur::cr(regle);
    evenement.texte = Explicateur::phrase(etat, evenement);
    return journal.noter(evenement);
}

int Effets::noter(const std::string& regle, const std::map<std::string, int>& parametres) {
    return noter(regle, regle, parametres, "moteur");
}

ObjetId Effets::piocher(JoueurId joueur) {
    const ObjetId objet = etat.piocher(joueur);
    if (objet == kAucunObjet) return kAucunObjet;

    noter("piocher", {{"joueur", joueur}, {"objet", objet}});
    return objet;
}

int Effets::deplacer(JoueurId joueur, ObjetId objet, Zone destination, const std::string& regle) {
    const Zone origine = etat.objets[objet].zone;
    etat.deplacer(objet, destination);
    return noter("deplacer", regle, {{"joueur", joueur}, {"objet", objet}, {"origine", static_cast<int>(origine)}, {"arrivee", static_cast<int>(destination)}}, "moteur");
}

int Effets::jouerTerrain(JoueurId joueur, ObjetId objet) {
    etat.deplacer(objet, Zone::ChampDeBataille);
    ++etat.joueurs[joueur].terrainsJoues;
    return noter("jouer_terrain", {{"joueur", joueur}, {"objet", objet}});
}

int Effets::engager(JoueurId joueur, ObjetId objet, bool engage) {
    etat.engager(objet, engage);
    return noter("engager", {{"joueur", joueur}, {"objet", objet}, {"engage", engage ? 1 : 0}});
}

int Effets::produireMana(JoueurId joueur, ObjetId source, Mana mana) {
    etat.ajouterMana(joueur, mana, 1);
    return noter("produire_mana", {{"joueur", joueur}, {"objet", source}, {"mana", static_cast<int>(mana)}});
}

int Effets::changerVie(JoueurId cible, int delta) {
    etat.changerVie(cible, delta);
    return noter("changer_vie", {{"cible", cible}, {"variation", delta}, {"vie", etat.joueurs[cible].vie}});
}

void Effets::viderReserves() {
    for (JoueurId id = 0; id < etat.nbJoueurs(); ++id) {
        const int perdu = etat.viderReserve(id);
        if (perdu > 0) noter("vider_reserve", {{"joueur", id}, {"mana", perdu}});
    }
}

int Effets::degager(JoueurId joueur) {
    const int degagees = etat.degagerTout(joueur);
    if (degagees == 0) return -1;
    return noter("degagement", {{"joueur", joueur}, {"cartes", degagees}});
}

int Effets::finEtape(JoueurId joueur) {
    return noter("fin_d_etape", {{"joueur", joueur}, {"etape", static_cast<int>(etat.etape)}});
}

int Effets::entrerEtape(Etape etape) {
    etat.etape = etape;
    return noter("debut_etape", {{"joueur", etat.joueurActif}, {"tour", etat.tour}, {"etape", static_cast<int>(etape)}});
}

int Effets::sauterPioche(JoueurId joueur) {
    return noter("pioche_sautee", {{"joueur", joueur}});
}

int Effets::finDuTour(JoueurId joueur) {
    etat.finDuTour();
    return noter("fin_du_tour", {{"joueur", joueur}, {"tour", etat.tour}, {"joueurActif", etat.joueurActif}});
}

}
