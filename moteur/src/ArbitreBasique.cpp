#include "magic/ArbitreBasique.hpp"

#include <stdexcept>

#include "Tools.hpp"

namespace magic {

static const char* const kRegles[] = {
    "joueur_inconnu",
    "objet_inconnu",
    "zone_inconnue",
    "action_debug",
    "bibliotheque_vide",
    "pas_son_tour",
    "phase_non_terminable",
    "terrain_hors_phase",
    "terrain_pas_en_main",
    "terrain_pas_un_terrain",
    "terrain_deja_joue",
    "mana_pas_en_jeu",
    "mana_aucune_capacite",
    "mana_deja_engage",
    "mana_a_choisir",
    "mana_impossible",
};

std::vector<std::string> ArbitreBasique::regles() {
    std::vector<std::string> noms;
    for (const char* nom : kRegles) noms.push_back(nom);
    return noms;
}

static Verdict refuser(const std::string& regle) {
    bool connue = false;
    for (const char* nom : kRegles) {
        if (regle == nom) connue = true;
    }
    if (!connue) throw std::logic_error("Règle absente de la liste de l'arbitre : " + regle);

    Verdict verdict;
    verdict.regle = regle;
    return verdict;
}

static bool estActionDebug(TypeAction type) {
    return type == TypeAction::Piocher || type == TypeAction::Deplacer || type == TypeAction::Engager ||
           type == TypeAction::Degager || type == TypeAction::ChangerVie || type == TypeAction::FinDuTour;
}

static bool utiliseUnObjet(TypeAction type) {
    return type == TypeAction::Deplacer || type == TypeAction::Engager || type == TypeAction::Degager ||
           type == TypeAction::JouerTerrain || type == TypeAction::ActiverCapaciteMana;
}

Verdict ArbitreBasique::valider(const Etat& etat, JoueurId joueur, const Action& action) const {
    const TypeAction type = action.type;

    if (!etat.joueurValide(joueur)) return refuser("joueur_inconnu");
    if (type == TypeAction::ChangerVie && !etat.joueurValide(action.cible)) return refuser("joueur_inconnu");
    if (utiliseUnObjet(type) && !etat.objetValide(action.objet)) return refuser("objet_inconnu");
    if (type == TypeAction::Deplacer && action.zone == Zone::Nombre) return refuser("zone_inconnue");

    if (estActionDebug(type)) {
        if (!etat.modeBac) return refuser("action_debug");
        if (type == TypeAction::Piocher && bibliotheque_vide(etat, joueur)) return refuser("bibliotheque_vide");
        return Verdict();
    }

    if (joueur != etat.joueurAttendu) return refuser("pas_son_tour");

    if (type == TypeAction::FinDePhase) {
        if (etat.phase != Phase::Principale1 && etat.phase != Phase::Attaquants && etat.phase != Phase::Principale2) {
            return refuser("phase_non_terminable");
        }
    }

    if (type == TypeAction::JouerTerrain) {
        if (!phase_principale(etat)) return refuser("terrain_hors_phase");
        if (!dans_la_main(etat, joueur, action.objet)) return refuser("terrain_pas_en_main");
        if (!est_un_terrain(etat, action.objet)) return refuser("terrain_pas_un_terrain");
        if (terrains_joues(etat, joueur) >= 1) return refuser("terrain_deja_joue");
    }

    if (type == TypeAction::ActiverCapaciteMana) {
        if (!sur_le_champ(etat, joueur, action.objet)) return refuser("mana_pas_en_jeu");
        const int couleurs = nb_couleurs_mana(etat, action.objet);
        if (couleurs == 0) return refuser("mana_aucune_capacite");
        if (deja_engage(etat, action.objet)) return refuser("mana_deja_engage");
        if (couleurs > 1 && action.mana == Mana::Nombre) return refuser("mana_a_choisir");
        if (action.mana != Mana::Nombre && !produit_mana(etat, action.objet, static_cast<int>(action.mana))) return refuser("mana_impossible");
    }

    return Verdict();
}

}
