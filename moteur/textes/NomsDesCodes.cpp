#include "textes/NomsDesCodes.hpp"

#include "codes/GenresDeChoix.hpp"
#include "codes/GenresDeTrace.hpp"

#include "codes/Couleurs.hpp"
#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Zones.hpp"

static const char* const zones[] = {"bibliotheque", "main", "champ_de_bataille", "cimetiere", "exil", "pile", "nulle_part"};
static const char* const etapes[] = {"degagement", "entretien", "pioche", "principale1", "debut_combat", "attaquants", "bloqueurs",
                                     "degats_initiative", "degats", "fin_combat", "principale2", "fin", "nettoyage"};
static const char* const phases[] = {"debut", "debut", "debut", "principale1", "combat", "combat", "combat",
                                     "combat", "combat", "combat", "principale2", "fin", "fin"};
static const char* const nomsDEtapes[] = {"dégagement", "entretien", "pioche", "phase principale 1", "début du combat",
                                          "déclaration des attaquants", "déclaration des bloqueurs", "dégâts d'initiative",
                                          "dégâts de combat", "fin du combat", "phase principale 2", "fin de tour", "nettoyage"};
static const char* const symboles[] = {"W", "U", "B", "R", "G", "C"};
static const char* const couleurs[] = {"blanc", "bleu", "noir", "rouge", "vert", "incolore"};
static const char* const motsCles[] = {"vol", "portée", "vigilance", "lien de vie", "célérité", "défenseur", "contact mortel",
                                       "initiative", "double initiative", "piétinement", "menace", "flash", "prouesse", "enchanter",
                                       "affinité", "toucher terre", "combattre", "meuler", "regard", "indestructible",
                                       "défense talismanique"};

static const char* const decisions[] = {"priorité", "attaquants", "bloqueurs", "répartition", "choix"};

static std::string lire(const char* const noms[], int taille, int code) {
    if (code < 0 || code >= taille) {
        return "?";
    }
    return noms[code];
}

std::string cleDeZone(int zone) {
    return lire(zones, zone_nulle_part + 1, zone);
}

std::string cleDEtape(int etape) {
    return lire(etapes, etape_nettoyage + 1, etape);
}

std::string cleDePhase(int etape) {
    return lire(phases, etape_nettoyage + 1, etape);
}

std::string nomDEtape(int etape) {
    return lire(nomsDEtapes, etape_nettoyage + 1, etape);
}

std::string symboleDeCouleur(int couleur) {
    return lire(symboles, nombre_de_couleurs, couleur);
}

std::string nomDeCouleur(int couleur) {
    return lire(couleurs, nombre_de_couleurs, couleur);
}

std::string nomDeMotCle(int motCle) {
    return lire(motsCles, mot_cle_defense_talismanique + 1, motCle);
}

std::string nomDeDecision(int decision) {
    return lire(decisions, decision_choix + 1, decision);
}

static std::string signe(int n) {
    return (n < 0 ? "" : "+") + std::to_string(n);
}

std::string nomDeCompteur(int force, int endurance) {
    return signe(force) + "/" + signe(endurance);
}

std::string cleDuGenreDeChoix(int genre) {
    const char* cles[] = {"defausse", "surveillance", "oui_non", "legende", "cible", "fabrication"};
    return genre >= 0 && genre <= choix_fabrication ? cles[genre] : "?";
}

std::string cleDuGenreDeTrace(int genre) {
    const char* cles[] = {"joueur", "regle", "ajoute", "retire"};
    return genre >= 0 && genre < nombre_de_genres_de_trace ? cles[genre] : "?";
}
