#include "textes/TextesDesFaits.hpp"

#include "codes/Zones.hpp"
#include "textes/NomsDesCodes.hpp"
#include "textes/TextesDesRefus.hpp"

// sens possibles : joueur, objet, zone, etape, couleur, mot_cle, decision, refus,
// evenement (numéro du journal), cible (joueur si l'argument précédent vaut 1, sinon objet), nombre
static const std::map<std::string, std::vector<std::string>> contraintes = {
    // actions du joueur
    {"demandeur", {"joueur"}},
    {"demande_passer", {"joueur"}},
    {"demande_abandon", {"joueur"}},
    {"demande_activer", {"joueur", "objet", "nombre", "nombre"}},
    {"demande_activer_mana", {"joueur", "objet", "couleur"}},
    {"demande_lancer_sort", {"joueur", "objet", "nombre", "nombre"}},
    {"demande_attaque", {"joueur", "objet", "joueur"}},
    {"demande_attaque_planeswalker", {"joueur", "objet", "objet"}},
    {"demande_blocage", {"joueur", "objet", "objet"}},
    {"demande_repartition", {"joueur", "objet", "objet", "nombre"}},
    {"demande_cible", {"joueur", "nombre", "nombre", "cible"}},
    {"demande_choisir", {"joueur"}},
    {"fin_attaquants", {"joueur"}},
    {"fin_bloqueurs", {"joueur"}},
    {"fin_repartition", {"joueur", "objet"}},
    // partie et joueurs
    {"commencer", {"evenement"}},
    {"main_de_depart", {"joueur", "nombre", "evenement"}},
    {"joueur_actif", {"joueur"}},
    {"etape", {"etape"}},
    {"debut_etape", {"etape", "evenement"}},
    {"fin_etape", {"evenement"}},
    {"attente", {"joueur", "decision"}},
    {"refus", {"refus", "nombre"}},
    {"vie", {"joueur", "nombre"}},
    {"energie", {"joueur", "nombre"}},
    {"mana", {"joueur", "couleur", "nombre"}},
    {"terrains_joues", {"joueur", "nombre"}},
    // objets
    {"objet", {"objet", "joueur", "zone"}},
    {"proprietaire", {"objet", "joueur"}},
    {"position", {"objet", "nombre"}},
    {"engage", {"objet"}},
    {"arrive_au_tour", {"objet", "nombre"}},
    {"compteur", {"objet", "nombre", "nombre", "nombre"}},
    {"degats_marques", {"objet", "nombre"}},
    {"attache_a", {"objet", "objet"}},
    {"stats", {"objet", "nombre", "nombre"}},
    {"a_mot_cle", {"objet", "mot_cle"}},
    {"recalculer", {"objet"}},
    {"deduire", {"objet"}},
    {"deduire_capacites_passives", {"objet"}},
    {"stats_imprimees", {"objet", "nombre", "nombre"}},
    {"empiler_de", {"joueur"}},
    // pioche et déplacements
    {"piocher", {"joueur", "evenement"}},
    {"dessus", {"joueur", "objet", "nombre"}},
    {"prendre_dessus", {"joueur", "evenement"}},
    {"deplacer", {"objet", "zone"}},
    {"deplacer_chez", {"objet", "zone", "joueur"}},
    {"derniere_position", {"objet", "nombre"}},
    {"placer", {"objet", "zone", "joueur"}},
    {"entrer", {"objet", "zone"}},
    // terrains, sorts et pile
    {"demande_jouer_terrain", {"joueur", "objet"}},
    {"jouer_terrain", {"joueur", "objet"}},
    {"lancer", {"joueur", "objet", "nombre", "nombre"}},
    {"element_pile", {"nombre", "nombre", "nombre", "objet", "joueur", "nombre", "nombre", "nombre"}},
    {"cible_element", {"nombre", "nombre", "nombre", "cible"}},
    // combat
    {"attaque", {"objet", "joueur"}},
    {"attaque_planeswalker", {"objet", "objet"}},
    {"bloque", {"objet", "objet"}},
};

const std::map<std::string, std::vector<std::string>>& argumentsDesContraintes() {
    return contraintes;
}

static std::string nomDeLObjet(const Etat& etat, int id) {
    const Objet& objet = etat.objets[id];
    const std::string nom = objet.zone == zone_bibliotheque ? "carte" : objet.carte->nomAffiche;
    return nom + " #" + std::to_string(id);
}

static std::string rendre(const Etat& etat, const std::string& sens, int v, int precedent) {
    if (v < 0) {
        return std::to_string(v);       // -1 : aucun
    }
    if (sens == "cible") {
        return rendre(etat, precedent == 1 ? "joueur" : "objet", v, 0);
    }
    if (sens == "joueur" && v < etat.joueurs.size()) {
        return etat.joueurs[v].nom;
    }
    if (sens == "objet" && v < etat.objets.size()) {
        return nomDeLObjet(etat, v);
    }
    if (sens == "evenement") {
        return "[" + std::to_string(v) + "]";
    }
    std::string nom = "?";
    if (sens == "zone") {
        nom = cleDeZone(v);
    } else if (sens == "etape") {
        nom = nomDEtape(v);
    } else if (sens == "couleur") {
        nom = nomDeCouleur(v);
    } else if (sens == "mot_cle") {
        nom = nomDeMotCle(v);
    } else if (sens == "decision") {
        nom = nomDeDecision(v);
    } else if (sens == "refus") {
        nom = cleDuRefus(v);
    }
    return nom == "?" ? std::to_string(v) : nom;
}

static bool estUnEntier(const std::string& texte) {
    const size_t debut = !texte.empty() && texte[0] == '-' ? 1 : 0;
    return texte.size() > debut && texte.find_first_not_of("0123456789", debut) == std::string::npos;
}

static std::string argumentsLisibles(const Etat& etat, const std::vector<std::string>& sens, const std::string& arguments) {
    std::string texte;
    size_t debut = 0;
    int precedent = 0;
    for (size_t rang = 0; debut < arguments.size(); rang++) {
        size_t virgule = arguments.find(", ", debut);
        const size_t fin = virgule == std::string::npos ? arguments.size() : virgule;
        const std::string argument = arguments.substr(debut, fin - debut);
        if (rang > 0) {
            texte += ", ";
        }
        if (rang < sens.size() && estUnEntier(argument)) {
            const int v = std::stoi(argument);
            texte += rendre(etat, sens[rang], v, precedent);
            precedent = v;
        } else {
            texte += argument;
        }
        debut = virgule == std::string::npos ? arguments.size() : virgule + 2;
    }
    return texte;
}

std::string faitsLisibles(const Etat& etat, const std::string& faits) {
    std::string texte;
    size_t i = 0;
    while (i < faits.size()) {
        const size_t ouvrante = faits.find('(', i);
        const size_t fermante = faits.find(')', i);
        if (ouvrante == std::string::npos || fermante == std::string::npos || fermante < ouvrante) {
            break;
        }
        const size_t avantLeNom = faits.find_last_of(" ,", ouvrante);
        const size_t debutDuNom = avantLeNom == std::string::npos || avantLeNom < i ? i : avantLeNom + 1;
        const auto trouvee = contraintes.find(faits.substr(debutDuNom, ouvrante - debutDuNom));
        const std::string arguments = faits.substr(ouvrante + 1, fermante - ouvrante - 1);
        texte += faits.substr(i, ouvrante + 1 - i);
        texte += trouvee == contraintes.end() ? arguments : argumentsLisibles(etat, trouvee->second, arguments);
        texte += ")";
        i = fermante + 1;
    }
    return texte + faits.substr(i);
}
