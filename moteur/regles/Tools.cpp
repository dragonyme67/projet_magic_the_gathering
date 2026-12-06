#include "Tools.hpp"

bool bibliotheque_vide(const magic::Etat& etat, int joueur) {
    return etat.joueurs[joueur].zone(magic::Zone::Bibliotheque).empty();
}

void refuser(Verdict& verdict, const std::string& regle) {
    if (verdict.regle.empty()) verdict.regle = regle;
}

bool phase_principale(const magic::Etat& etat) {
    return etat.phase == magic::Phase::Principale1 || etat.phase == magic::Phase::Principale2;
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
