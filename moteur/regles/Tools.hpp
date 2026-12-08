#pragma once

#include <string>

#include "magic/Etat.hpp"
#include "magic/Action.hpp"
#include "magic/Ciblage.hpp"
#include "magic/Cout.hpp"

struct Verdict {
    std::string regle;
};

const int kActionPiocher = static_cast<int>(magic::TypeAction::Piocher);
const int kActionEngager = static_cast<int>(magic::TypeAction::Engager);
const int kActionDegager = static_cast<int>(magic::TypeAction::Degager);
const int kManaAucun = static_cast<int>(magic::Mana::Nombre);
const int kActionJouerTerrain = static_cast<int>(magic::TypeAction::JouerTerrain);

bool bibliotheque_vide(const magic::Etat& etat, int joueur);
bool phase_principale(const magic::Etat& etat);
bool dans_la_main(const magic::Etat& etat, int joueur, int objet);
bool est_un_terrain(const magic::Etat& etat, int objet);
bool sur_le_champ(const magic::Etat& etat, int joueur, int objet);
bool deja_engage(const magic::Etat& etat, int objet);
int nb_couleurs_mana(const magic::Etat& etat, int objet);
bool produit_mana(const magic::Etat& etat, int objet, int mana);
int terrains_joues(const magic::Etat& etat, int joueur);
void refuser(Verdict& verdict, const std::string& regle);
bool est_un_permanent_controle(const magic::Etat& etat, int joueur, int objet);
bool a_le_mal_d_invocation(const magic::Etat& etat, int objet);
bool a_le_type(const magic::Etat& etat, int objet, const std::string& type);
bool a_un_mot_cle(const magic::Etat& etat, int objet, const std::string& mot);
bool est_un_ephemere(const magic::Etat& etat, int objet);
bool peut_etre_lance_maintenant(const magic::Etat& etat, int joueur, int objet);
int nb_artefacts(const magic::Etat& etat, int joueur);
// coût de la carte avec les réductions (Affinity) ; {X} reste à remplacer par la valeur choisie
magic::Cout cout_effectif(const magic::Etat& etat, int joueur, int objet);
// `lanceur` : contrôleur du sort ; `source` : la carte qui cible (jamais sa propre cible)
bool cible_legale(const magic::Etat& etat, int lanceur, int source, const magic::Exigence& exigence, const magic::Cible& cible);
std::vector<magic::Cible> cibles_possibles(const magic::Etat& etat, int lanceur, int source, const magic::Exigence& exigence);

// caractéristiques courantes : valeur imprimée + compteurs (« * » compte pour 0)
int force_courante(const magic::Etat& etat, int objet);
int endurance_courante(const magic::Etat& etat, int objet);
bool peut_attaquer(const magic::Etat& etat, int objet);
bool existe_attaquant_possible(const magic::Etat& etat, int joueur);
bool existe_bloqueur_possible(const magic::Etat& etat, int joueur);
// vol et portée
bool peut_bloquer(const magic::Etat& etat, int bloqueur, int attaquant);
bool a_l_initiative(const magic::Etat& etat, int objet);
bool inflige_des_degats_dans(const magic::Etat& etat, int objet, magic::Etape etape);
// dégâts qui suffisent à détruire `cible` si `source` les inflige (1 avec le contact mortel)
int degats_letaux(const magic::Etat& etat, int source, int cible);
bool est_dans_le_combat(const magic::Etat& etat, int objet);
bool y_a_t_il_un_combat(const magic::Etat& etat);
bool une_creature_a_l_initiative(const magic::Etat& etat);
int nb_compteurs(const magic::Etat& etat, int objet, const std::string& nom);
int energie_de(const magic::Etat& etat, int joueur);
bool mode_bac(const magic::Etat& etat);
bool peut_annuler_mana(const magic::Etat& etat, int joueur, int objet);
