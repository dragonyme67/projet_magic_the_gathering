#include "textes/TextesDesRefus.hpp"

#include "codes/Refus.hpp"

struct TexteDeRefus {
    const char* cle;
    const char* phrase;
    const char* regle;
};

static const TexteDeRefus textes[nombre_de_refus] = {
    {"aucun", "Action acceptée.", ""},
    {"pas_la_priorite", "Vous n'avez pas la priorité.", "117.1"},
    {"pas_son_tour", "On ne joue un terrain que pendant son tour.", "305.1"},
    {"terrain_hors_phase", "On ne joue un terrain qu'en phase principale.", "305.1"},
    {"terrain_pas_en_main", "Ce terrain n'est pas dans votre main.", ""},
    {"terrain_pas_un_terrain", "Cette carte n'est pas un terrain.", ""},
    {"terrain_deja_joue", "Vous avez déjà joué un terrain ce tour-ci.", "305.2"},
    {"mana_pas_en_jeu", "Cette source de mana n'est pas sur votre champ de bataille.", ""},
    {"mana_aucune_capacite", "Cette carte ne produit pas de mana.", ""},
    {"mana_impossible", "Cette source ne produit pas ce mana.", ""},
    {"mana_deja_engage", "Cette source de mana est déjà engagée.", ""},
    {"mana_mal_d_invocation", "Cette créature ne peut pas encore s'engager pour produire du mana : elle a le mal d'invocation.", "302.6"},
    {"mana_insuffisant", "Mana insuffisant : il manque {valeur} mana.", "601.2h"},
    {"sort_pas_en_main", "Ce sort n'est pas dans votre main.", "601.2a"},
    {"sort_est_un_terrain", "Un terrain ne se lance pas : il se joue.", "305.9"},
    {"x_invalide", "Cette valeur de X n'est pas permise pour ce sort.", "601.2b"},
    {"sort_pas_son_tour", "Ce sort ne se lance que pendant votre tour.", "307.1"},
    {"sort_hors_phase", "Ce sort ne se lance qu'en phase principale.", "307.1"},
    {"sort_pile_non_vide", "Ce sort ne se lance que lorsque la pile est vide.", "307.1"},
    {"terrain_pile_non_vide", "On ne joue un terrain que lorsque la pile est vide.", "305.1"},
    {"pas_de_declaration", "Ce n'est pas la décision attendue de vous.", "508.1"},
    {"attaquant_double", "Cette créature est déjà déclarée attaquante.", "508.1"},
    {"cible_attaque_invalide", "On n'attaque qu'un adversaire.", "508.1b"},
    {"attaquant_invalide", "Seule une de vos créatures sur le champ de bataille peut attaquer.", "508.1a"},
    {"attaquant_mal_d_invocation", "Cette créature ne peut pas encore attaquer : elle a le mal d'invocation.", "302.6"},
    {"attaquant_engage", "Une créature engagée ne peut pas attaquer.", "508.1a"},
    {"attaquant_defenseur", "Une créature avec Défenseur ne peut pas attaquer.", "702.3b"},
    {"bloqueur_double", "Une créature ne bloque qu'un seul attaquant.", "509.1a"},
    {"pas_un_attaquant", "Cette créature n'attaque pas.", "509.1"},
    {"bloqueur_invalide", "Seule une de vos créatures sur le champ de bataille peut bloquer.", "509.1a"},
    {"bloqueur_engage", "Une créature engagée ne peut pas bloquer.", "509.1a"},
    {"bloqueur_vol", "Une créature avec le vol ne peut être bloquée que par le vol ou la portée.", "702.9b"},
    {"menace", "Une créature avec la menace ne peut pas être bloquée par une seule créature.", "702.110b"},
    {"repartition_invalide", "Cette répartition ne vise pas les bloqueurs de cette créature.", "510.1"},
    {"repartition_somme", "Il faut répartir exactement la force de la créature.", "510.1"},
    {"repartition_letal", "Avec le piétinement, chaque bloqueur doit recevoir des dégâts létaux avant le surplus.", "702.19b"},
    {"partie_terminee", "La partie est terminée.", "104.1"},
    {"demande_impossible", "Cette action n'est pas possible maintenant.", ""},
    {"paiement_invalide", "Ce paiement ne correspond pas au coût du sort.", "601.2h"},
    {"pas_encore_gere", "Cette action n'est pas encore gérée par le nouveau moteur.", ""},
    {"nombre_de_cibles", "Ce sort ne demande pas ce nombre de cibles.", "601.2c"},
    {"cible_pas_un_joueur", "Cette cible ne peut pas être un joueur.", "601.2c"},
    {"cible_illegale", "Cette cible n'est pas un permanent en jeu qui convient.", "601.2c"},
    {"cible_type", "Cette cible n'est pas du type demandé.", "601.2c"},
    {"cible_controleur", "Cette cible n'est pas contrôlée par le bon joueur.", "601.2c"},
    {"cible_pas_attaquante", "Cette créature n'attaque pas (ou ne bloque pas).", "601.2c"},
    {"cible_pas_engagee", "Cette cible doit être engagée.", "601.2c"},
    {"cible_sans_mot_cle", "Cette cible n'a pas la capacité demandée.", "601.2c"},
    {"cible_force", "La force de cette créature est trop faible.", "601.2c"},
    {"cible_valeur", "La valeur de mana de cette cible est trop élevée.", "601.2c"},
    {"cible_defense_talismanique", "Ce permanent a la défense talismanique : un adversaire ne peut pas le cibler.", "702.11b"},
    {"pas_de_choix", "Aucune question ne t'est posée.", ""},
    {"reponse_invalide", "Cette réponse ({valeur}) ne fait pas partie des options.", ""},
    {"nombre_de_reponses", "Nombre de réponses incorrect ({valeur}).", ""},
    {"mode_invalide", "Ce mode n'existe pas pour ce sort.", "601.2b"},
    {"capacite_pas_en_jeu", "On n'active que les capacités d'un permanent qu'on contrôle.", "602.2"},
    {"capacite_inconnue", "Ce permanent n'a pas cette capacité activée.", "602.1"},
    {"capacite_engagee", "Ce permanent est déjà engagé : il ne peut pas payer {T}.", "602.5a"},
    {"capacite_mal_d_invocation", "Cette créature vient d'arriver : elle ne peut pas payer {T}.", "302.6"},
    {"energie_manquante", "Il manque {valeur} énergie.", "107.14"},
    {"pas_un_vehicule", "Ce permanent n'est pas un véhicule.", "702.122"},
    {"equipage_invalide", "L'équipage se compose d'autres créatures dégagées que vous contrôlez, chacune une fois.", "702.122a"},
    {"equipage_trop_faible", "L'équipage manque de force ({valeur}).", "702.122a"},
    {"loyaute_deja_activee", "Une seule capacité de loyauté par planeswalker et par tour.", "606.3"},
    {"loyaute_insuffisante", "Il manque {valeur} loyauté.", "606.6"},
    {"cible_critere", "Cette cible ne remplit pas toutes les conditions demandées.", "601.2c"},
    {"attaquant_interdit", "Cette créature ne peut pas attaquer.", "508.1c"},
    {"attaquant_seul", "Cette créature ne peut pas attaquer seule.", "508.1c"},
    {"bloqueur_interdit", "Cette créature ne peut pas bloquer.", "509.1b"},
    {"bloqueur_que_le_vol", "Cette créature ne peut bloquer que des créatures avec le vol.", "509.1b"},
    {"attaquant_imblocable", "Cette créature ne peut pas être bloquée par ce bloqueur.", "509.1b"},
    {"capacite_bloquee", "Les capacités activées de ce permanent ne peuvent pas être activées.", "602.5"},
    {"condition", "La condition pour activer cette capacité n'est pas remplie.", "602.5"},
    {"cout_impossible", "Le coût ne peut pas être payé : il manque {valeur} objet(s).", "601.2h"},
    {"noms_differents", "Les cartes choisies doivent avoir des noms différents.", ""},
};

std::string cleDuRefus(int refus) {
    if (refus < 0 || refus >= nombre_de_refus) {
        return "?";
    }
    return textes[refus].cle;
}

std::string phraseDuRefus(int refus, int valeur) {
    if (refus < 0 || refus >= nombre_de_refus) {
        return "Refus inconnu.";
    }
    std::string phrase = textes[refus].phrase;
    std::string marque = "{valeur}";
    int debut = phrase.find(marque);
    if (debut >= 0) {
        phrase.replace(debut, marque.size(), std::to_string(valeur));
    }
    return phrase;
}

std::string regleDuRefus(int refus) {
    if (refus < 0 || refus >= nombre_de_refus) {
        return "";
    }
    return textes[refus].regle;
}
