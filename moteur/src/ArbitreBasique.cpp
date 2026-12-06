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
    "pas_la_priorite",
    "terrain_hors_phase",
    "terrain_pile_non_vide",
    "terrain_pas_en_main",
    "terrain_pas_un_terrain",
    "terrain_deja_joue",
    "sort_pas_en_main",
    "sort_est_un_terrain",
    "sort_timing",
    "x_invalide",
    "energie_insuffisante",
    "paiement_invalide",
    "mana_insuffisant",
    "mana_pas_en_jeu",
    "mana_mal_d_invocation",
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
           type == TypeAction::Degager || type == TypeAction::ChangerVie || type == TypeAction::FinDuTour ||
           type == TypeAction::Empiler;
}

static bool utiliseUnObjet(TypeAction type) {
    return type == TypeAction::Deplacer || type == TypeAction::Engager || type == TypeAction::Degager ||
           type == TypeAction::Empiler || type == TypeAction::LancerSort || type == TypeAction::JouerTerrain || type == TypeAction::ActiverCapaciteMana;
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

    if (joueur != etat.joueurAttendu) return refuser("pas_la_priorite");

    if (type == TypeAction::JouerTerrain) {
        if (!phase_principale(etat)) return refuser("terrain_hors_phase");
        if (!etat.pile.empty()) return refuser("terrain_pile_non_vide");
        if (!dans_la_main(etat, joueur, action.objet)) return refuser("terrain_pas_en_main");
        if (!est_un_terrain(etat, action.objet)) return refuser("terrain_pas_un_terrain");
        if (terrains_joues(etat, joueur) >= 1) return refuser("terrain_deja_joue");
    }

    if (type == TypeAction::LancerSort) {
        if (!dans_la_main(etat, joueur, action.objet)) return refuser("sort_pas_en_main");
        if (est_un_terrain(etat, action.objet)) return refuser("sort_est_un_terrain");
        if (!peut_etre_lance_maintenant(etat, joueur, action.objet)) return refuser("sort_timing");

        const Cout cout = cout_effectif(etat, joueur, action.objet);
        if (action.x < 0 || (action.x > 0 && cout.x == 0)) return refuser("x_invalide");
        if (cout.energie > etat.joueurs[joueur].energie) {
            Verdict verdict = refuser("energie_insuffisante");
            verdict.parametres["manque"] = cout.energie - etat.joueurs[joueur].energie;
            return verdict;
        }

        const std::vector<int>& reserve = etat.joueurs[joueur].reserve;
        if (!action.paiement.empty()) {
            if (!depenseValide(reserve, cout, action.x, action.paiement)) return refuser("paiement_invalide");
        } else {
            std::vector<int> depense;
            int manque = 0;
            if (!payerCout(reserve, cout, action.x, depense, manque)) {
                Verdict verdict = refuser("mana_insuffisant");
                verdict.parametres["manque"] = manque;
                return verdict;
            }
        }
    }

    if (type == TypeAction::ActiverCapaciteMana) {
        if (!est_un_permanent_controle(etat, joueur, action.objet)) return refuser("mana_pas_en_jeu");
        const int couleurs = nb_couleurs_mana(etat, action.objet);
        if (couleurs == 0) return refuser("mana_aucune_capacite");
        if (deja_engage(etat, action.objet)) return refuser("mana_deja_engage");
        if (a_le_mal_d_invocation(etat, action.objet)) return refuser("mana_mal_d_invocation");
        if (couleurs > 1 && action.mana == Mana::Nombre) return refuser("mana_a_choisir");
        if (action.mana != Mana::Nombre && !produit_mana(etat, action.objet, static_cast<int>(action.mana))) return refuser("mana_impossible");
    }

    return Verdict();
}

}
