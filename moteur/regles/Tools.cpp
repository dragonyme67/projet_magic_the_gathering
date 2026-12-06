#include "Tools.hpp"

bool bibliotheque_vide(const magic::Etat& etat, int joueur) {
    return etat.joueurs[joueur].zone(magic::Zone::Bibliotheque).empty();
}

void refuser(Verdict& verdict, const std::string& regle) {
    if (verdict.regle.empty()) verdict.regle = regle;
}

bool phase_principale(const magic::Etat& etat) {
    return etat.etape == magic::Etape::Principale1 || etat.etape == magic::Etape::Principale2;
}

bool dans_la_main(const magic::Etat& etat, int joueur, int objet) {
    if (!etat.joueurValide(joueur) || !etat.objetValide(objet)) return false;
    const magic::Objet& carte = etat.objets[objet];
    return carte.zone == magic::Zone::Main && carte.proprietaire == joueur;
}

bool est_un_terrain(const magic::Etat& etat, int objet) {
    return etat.objetValide(objet) && etat.objets[objet].carte->estTerrain();
}

int terrains_joues(const magic::Etat& etat, int joueur) {
    if (!etat.joueurValide(joueur)) return 0;
    return etat.joueurs[joueur].terrainsJoues;
}

bool sur_le_champ(const magic::Etat& etat, int joueur, int objet) {
    if (!etat.joueurValide(joueur) || !etat.objetValide(objet)) return false;
    const magic::Objet& carte = etat.objets[objet];
    return carte.zone == magic::Zone::ChampDeBataille && carte.proprietaire == joueur;
}

bool deja_engage(const magic::Etat& etat, int objet) {
    return etat.objetValide(objet) && etat.objets[objet].engage;
}

int nb_couleurs_mana(const magic::Etat& etat, int objet) {
    if (!etat.objetValide(objet)) return 0;
    return etat.objets[objet].carte->manaProductible().size();
}

bool produit_mana(const magic::Etat& etat, int objet, int mana) {
    if (!etat.objetValide(objet)) return false;
    const std::vector<magic::Mana> possibles = etat.objets[objet].carte->manaProductible();
    for (magic::Mana m : possibles) {
        if (static_cast<int>(m) == mana) return true;
    }
    return false;
}

bool a_le_type(const magic::Etat& etat, int objet, const std::string& type) {
    if (!etat.objetValide(objet)) return false;
    return etat.objets[objet].carte->ligneType.find(type) != std::string::npos;  // npos = introuvable
}

bool a_un_mot_cle(const magic::Etat& etat, int objet, const std::string& mot) {
    return etat.objetValide(objet) && etat.objets[objet].carte->aMotCle(mot);
}

bool est_un_ephemere(const magic::Etat& etat, int objet) {
    return a_le_type(etat, objet, "Instant");
}

bool est_un_permanent_controle(const magic::Etat& etat, int joueur, int objet) {
    if (!etat.joueurValide(joueur) || !etat.objetValide(objet)) return false;
    const magic::Objet& carte = etat.objets[objet];
    return carte.zone == magic::Zone::ChampDeBataille && carte.controleur == joueur;
}

// dernier tour de son contrôleur : celui en cours si c'est le sien, sinon le précédent
bool a_le_mal_d_invocation(const magic::Etat& etat, int objet) {
    if (!a_le_type(etat, objet, "Creature") || a_un_mot_cle(etat, objet, "Haste")) return false;
    const magic::Objet& carte = etat.objets[objet];
    const int dernierTour = etat.joueurActif == carte.controleur ? etat.tour : etat.tour - 1;
    return carte.entreEnJeuAuTour >= dernierTour;
}

// éphémère ou « Flash » : à tout moment avec la priorité ; sinon phase principale, pile vide, son tour
bool peut_etre_lance_maintenant(const magic::Etat& etat, int joueur, int objet) {
    if (est_un_ephemere(etat, objet) || a_un_mot_cle(etat, objet, "Flash")) return true;
    return etat.joueurActif == joueur && phase_principale(etat) && etat.pile.empty();
}

int nb_artefacts(const magic::Etat& etat, int joueur) {
    int nombre = 0;
    for (const magic::Objet& objet : etat.objets) {
        if (objet.zone == magic::Zone::ChampDeBataille && objet.controleur == joueur && a_le_type(etat, objet.id, "Artifact")) ++nombre;
    }
    return nombre;
}

magic::Cout cout_effectif(const magic::Etat& etat, int joueur, int objet) {
    magic::Cout cout = magic::analyserCout(etat.objets[objet].carte->coutMana);
    if (a_un_mot_cle(etat, objet, "Affinity")) {
        const int reduction = nb_artefacts(etat, joueur);
        cout.generique -= reduction < cout.generique ? reduction : cout.generique;
    }
    return cout;
}
