#include "Gabarits.hpp"

namespace magic {

const Gabarit kGabarits[] = {
    // événements du moteur
    {"mise_en_place", "{joueur:joueur} mélange son deck et pioche {cartes} cartes.", ""},
    {"piocher", "{joueur:joueur} pioche {objet:objet}.", ""},
    {"deplacer", "{joueur:joueur} déplace {objet:objet} : {origine:zone} → {arrivee:zone}.", ""},
    {"jouer_terrain", "{joueur:joueur} joue {objet:objet}.", "305.1"},
    {"engager", "{joueur:joueur} engage {objet:objet}.", ""},
    {"produire_mana", "{joueur:joueur} ajoute {mana:mana} à sa réserve.", ""},
    {"changer_vie", "{cible:joueur} change de {variation} points de vie ({vie} PV).", ""},
    {"vider_reserve", "La réserve de {joueur:joueur} se vide ({mana} mana perdu).", ""},
    {"degagement", "{joueur:joueur} dégage {cartes} carte(s).", ""},
    {"passer_priorite", "{joueur:joueur} passe la priorité.", "117.3d"},
    {"empiler", "{joueur:joueur} met {objet:objet} sur la pile.", "601.2a"},
    {"lancer_sort", "{joueur:joueur} lance {objet:objet}.", "601.2"},
    {"payer_mana", "{joueur:joueur} paie {total} mana pour {objet:objet}.", "601.2h"},
    {"payer_energie", "{joueur:joueur} paie {energie} énergie pour {objet:objet} ({reste} restante(s)).", "107.14"},
    {"cibler_objet", "{objet:objet} cible {cible:objet}.", "601.2c"},
    {"cibler_joueur", "{objet:objet} cible {cible:joueur}.", "601.2c"},
    {"echec_cible", "{objet:objet} n'a plus de cible légale : il est sans effet.", "608.2b"},
    {"au_cimetiere", "{objet:objet} va au cimetière.", ""},
    {"choix_defausse", "{joueur:joueur} doit défausser {min} carte(s).", "514.1"},
    {"choix_surveillance", "{joueur:joueur} regarde le dessus de sa bibliothèque : il peut mettre jusqu'à {max} carte(s) au fond.", ""},
    {"choix_oui_non", "{joueur:joueur} doit répondre par oui ou par non.", ""},
    {"choix_mode", "{joueur:joueur} doit choisir un mode.", ""},
    {"choix_ordre", "{joueur:joueur} doit choisir l'ordre.", ""},
    {"choix_fait", "{joueur:joueur} a choisi ({cartes} élément(s)).", ""},
    {"surveillance_fond", "{joueur:joueur} met {objet:objet} au fond de sa bibliothèque.", ""},
    {"resolution", "{objet:objet} de {joueur:joueur} se résout.", "608.1"},
    {"fin_d_etape", "{joueur:joueur} termine l'étape {etape:etape}.", ""},
    {"debut_etape", "Tour {tour} de {joueur:joueur} : étape {etape:etape}.", ""},
    {"pioche_sautee", "{joueur:joueur} saute sa pioche (premier tour de la partie).", "103.8a"},
    {"defausser", "{joueur:joueur} défausse {objet:objet}.", "514.1"},
    {"fin_du_tour", "Fin du tour de {joueur:joueur}. Tour {tour} : {joueurActif:joueur} joue.", ""},

    // refus de l'arbitre de base
    {"joueur_inconnu", "Joueur inconnu.", ""},
    {"objet_inconnu", "Carte inconnue.", ""},
    {"zone_inconnue", "Zone inconnue.", ""},
    {"action_debug", "Cette action n'existe que dans le bac à sable.", ""},
    {"bibliotheque_vide", "La bibliothèque est vide.", ""},
    {"choix_en_attente", "Une décision est attendue avant toute autre action.", ""},
    {"aucun_choix", "Aucun choix n'est en attente.", ""},
    {"pas_a_vous_de_choisir", "Ce n'est pas à vous de choisir.", ""},
    {"choix_hors_options", "Ce choix ne fait pas partie des options (ou est répété).", ""},
    {"choix_nombre", "Il faut choisir entre {min} et {max} élément(s).", ""},
    {"mode_invalide", "Ce mode n'existe pas.", "601.2b"},
    {"nombre_de_cibles", "Ce sort demande {attendu} cible(s) : vous en donnez {donne}.", "601.2c"},
    {"cible_illegale", "La cible n°{index} n'est pas légale.", "601.2c"},
    {"pas_la_priorite", "Vous n'avez pas la priorité.", "117.1"},
    {"pas_son_tour", "Ce n'est pas votre tour.", ""},
    {"terrain_hors_phase", "On ne joue un terrain qu'en phase principale.", "305.1"},
    {"terrain_pile_non_vide", "On ne joue un terrain que lorsque la pile est vide.", "305.1"},
    {"terrain_pas_en_main", "Ce terrain n'est pas dans votre main.", ""},
    {"terrain_pas_un_terrain", "Cette carte n'est pas un terrain.", ""},
    {"terrain_deja_joue", "Vous avez déjà joué un terrain ce tour-ci.", "305.2"},
    {"sort_pas_en_main", "Ce sort n'est pas dans votre main.", "601.2a"},
    {"sort_est_un_terrain", "Un terrain ne se lance pas : il se joue.", "305.9"},
    {"sort_timing", "Ce sort ne se lance qu'en phase principale de votre tour, quand la pile est vide.", "307.1"},
    {"x_invalide", "Cette valeur de X n'est pas permise pour ce sort.", "601.2b"},
    {"energie_insuffisante", "Il vous manque {manque} énergie.", "107.14"},
    {"paiement_invalide", "Ce paiement ne correspond pas au coût du sort.", "601.2h"},
    {"mana_insuffisant", "Mana insuffisant : il manque {manque} mana.", "601.2h"},
    {"mana_mal_d_invocation", "Cette créature n'est pas sous votre contrôle depuis le début de votre tour.", "302.6"},
    {"mana_pas_en_jeu", "Cette source de mana n'est pas sur votre champ de bataille.", ""},
    {"mana_aucune_capacite", "Cette carte ne produit pas de mana.", ""},
    {"mana_deja_engage", "Cette source de mana est déjà engagée.", ""},
    {"mana_a_choisir", "Cette source produit plusieurs couleurs : choisissez-en une.", ""},
    {"mana_impossible", "Cette source ne produit pas ce mana.", ""},

    // règles de Regles.chrpp (arbitre CHR, débranché)
    {"pioche_manuelle", "La pioche se fait au début du tour.", ""},
    {"terrain_pas_en_jeu", "Ce terrain n'est pas sur votre champ de bataille.", ""},
    {"terrain_deja_engage", "Ce terrain est déjà engagé.", ""},

    // hors arbitre
    {"aucune_partie", "Aucune partie en cours.", ""},
};

const int kNbGabarits = sizeof(kGabarits) / sizeof(kGabarits[0]);

}
