#include "magic/Explicateur.hpp"

namespace magic {

std::string Explicateur::refus(const std::string& regle) {
    if (regle == "joueur_inconnu") return "Joueur inconnu.";
    if (regle == "objet_inconnu") return "Carte inconnue.";
    if (regle == "zone_inconnue") return "Zone inconnue.";
    if (regle == "action_debug") return "Cette action n'existe que dans le bac à sable.";
    if (regle == "bibliotheque_vide") return "La bibliothèque est vide.";
    if (regle == "pas_son_tour") return "Ce n'est pas votre tour.";
    if (regle == "phase_non_terminable") return "Cette phase ne se termine pas par cette action.";
    if (regle == "pioche_manuelle") return "La pioche se fait au début du tour.";
    if (regle == "terrain_hors_phase") return "On ne joue un terrain qu'en phase principale.";
    if (regle == "terrain_pas_en_main") return "Ce terrain n'est pas dans votre main.";
    if (regle == "terrain_pas_un_terrain") return "Cette carte n'est pas un terrain.";
    if (regle == "terrain_deja_joue") return "Vous avez déjà joué un terrain ce tour-ci.";
    if (regle == "terrain_pas_en_jeu") return "Ce terrain n'est pas sur votre champ de bataille.";
    if (regle == "terrain_deja_engage") return "Ce terrain est déjà engagé.";
    if (regle == "mana_pas_en_jeu") return "Cette source de mana n'est pas sur votre champ de bataille.";
    if (regle == "mana_aucune_capacite") return "Cette carte ne produit pas de mana.";
    if (regle == "mana_deja_engage") return "Cette source de mana est déjà engagée.";
    if (regle == "mana_a_choisir") return "Cette source produit plusieurs couleurs : choisissez-en une.";
    if (regle == "mana_impossible") return "Cette source ne produit pas ce mana.";
    return "Action refusée (règle " + regle + ").";
}

}
