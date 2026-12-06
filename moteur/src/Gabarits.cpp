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
    {"pas_la_priorite", "Vous n'avez pas la priorité.", "117.1"},
    {"pas_son_tour", "Ce n'est pas votre tour.", ""},
    {"terrain_hors_phase", "On ne joue un terrain qu'en phase principale.", "305.1"},
    {"terrain_pile_non_vide", "On ne joue un terrain que lorsque la pile est vide.", "305.1"},
    {"terrain_pas_en_main", "Ce terrain n'est pas dans votre main.", ""},
    {"terrain_pas_un_terrain", "Cette carte n'est pas un terrain.", ""},
    {"terrain_deja_joue", "Vous avez déjà joué un terrain ce tour-ci.", "305.2"},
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
