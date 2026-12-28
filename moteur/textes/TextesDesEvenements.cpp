#include "textes/TextesDesEvenements.hpp"

#include "codes/Evenements.hpp"
#include "textes/NomsDesCodes.hpp"
#include "textes/TextesDesRefus.hpp"

struct GabaritDEvenement {
    const char* cle;
    const char* phrase;
    const char* regle;
    std::vector<std::string> noms;          // noms de a, b, c, d
};

static const GabaritDEvenement gabarits[nombre_d_evenements] = {
    {"refus", "Refusé : {refus:refus}", "", {"refus", "valeur"}},
    {"engager", "{objet:objet} est engagé.", "", {"objet"}},
    {"debut_de_partie", "La partie commence.", "103", {}},
    {"debut_etape", "Tour {tour} : {etape:etape}.", "500", {"etape", "tour"}},
    {"passer_priorite", "{joueur:joueur} passe la priorité.", "117.3d", {"joueur"}},
    {"piocher", "{joueur:joueur} pioche {objet:objet}.", "121.1", {"joueur", "objet"}},
    {"pioche_vide", "{joueur:joueur} pioche dans une bibliothèque vide.", "121.4", {"joueur"}},
    {"jouer_terrain", "{joueur:joueur} joue {objet:objet}.", "305.1", {"joueur", "objet"}},
    {"produire_mana", "{joueur:joueur} ajoute {quantite} mana {couleur:couleur} à sa réserve.", "106.4", {"joueur", "couleur", "quantite"}},
    {"lancer_sort", "{joueur:joueur} lance {objet:objet}.", "601.2", {"joueur", "objet"}},
    {"resolution", "{objet:objet} se résout.", "608.1", {"objet"}},
    {"attaquant_vers_joueur", "{objet:objet} attaque {cible:joueur}.", "508.1", {"objet", "cible"}},
    {"bloquer", "{objet:objet} bloque {cible:objet}.", "509.1", {"objet", "cible"}},
    {"degats_joueur", "{objet:objet} inflige {montant} dégât(s) à {cible:joueur}.", "120.3", {"objet", "cible", "montant"}},
    {"degats_objet", "{objet:objet} inflige {montant} dégât(s) à {cible:objet}.", "120.3", {"objet", "cible", "montant"}},
    {"lien_de_vie", "{objet:objet} a le lien de vie : {cible:joueur} gagne {variation} PV.", "702.15", {"objet", "cible", "variation"}},
    {"repartir_degats", "Les dégâts de {objet:objet} sont répartis entre ses bloqueurs.", "510.1", {"objet"}},
    {"meurt", "{objet:objet} meurt.", "704.5", {"objet"}},
    {"defaite", "{joueur:joueur} perd la partie.", "704.5", {"joueur"}},
    {"victoire", "{gagnant:joueur} gagne la partie.", "104.2a", {"gagnant"}},
    {"partie_nulle", "Partie nulle : les deux joueurs ont perdu en même temps.", "104.4a", {}},
    {"echec_cible", "{objet:objet} n'a plus de cible légale : il est sans effet.", "608.2b", {"objet"}},
    {"gagner_vie", "{joueur:joueur} gagne {quantite} PV ({source:objet}).", "119.3", {"joueur", "quantite", "source"}},
    {"perdre_vie", "{joueur:joueur} perd {quantite} PV ({source:objet}).", "119.3", {"joueur", "quantite", "source"}},
    {"gagner_energie", "{joueur:joueur} reçoit {quantite} énergie.", "122.1", {"joueur", "quantite"}},
    {"detruire", "{objet:objet} est détruit.", "701.8", {"objet"}},
    {"exiler", "{objet:objet} est exilé.", "701.13", {"objet"}},
    {"renvoyer_en_main", "{objet:objet} retourne dans la main de son propriétaire.", "400.7", {"objet"}},
    {"degager", "{objet:objet} est dégagé.", "701.26", {"objet"}},
    {"bonus", "{objet:objet} prend {force}/{endurance} jusqu'à la fin du tour.", "611.2a", {"objet", "force", "endurance"}},
    {"donner_mot_cle", "{objet:objet} acquiert {mot_cle:mot_cle} jusqu'à la fin du tour.", "611.2a", {"objet", "mot_cle"}},
    {"compteurs", "{objet:objet} reçoit {nombre} marqueur(s) +1/+1.", "122.1", {"objet", "nombre"}},
    {"defausser", "{joueur:joueur} défausse {objet:objet}.", "701.9", {"joueur", "objet"}},
    {"au_fond", "{joueur:joueur} met une carte au fond de sa bibliothèque.", "701.22", {"joueur"}},
    {"regle_des_legendes", "Règle des légendes : {objet:objet} de {joueur:joueur} va au cimetière.", "704.5j", {"joueur", "objet"}},
    {"creer_jeton", "{joueur:joueur} crée un jeton {objet:objet}.", "111.2", {"joueur", "objet"}},
    {"activer_capacite", "{joueur:joueur} active une capacité de {objet:objet}.", "602.2", {"joueur", "objet"}},
    {"sacrifier", "{objet:objet} est sacrifié.", "701.17", {"objet"}},
    {"prevenir", "{source:objet} prévient les dégâts de combat aux joueurs ce tour.", "615.1", {"source"}},
    {"piloter", "{joueur:joueur} pilote {objet:objet}.", "702.122", {"joueur", "objet"}},
    {"devient_creature", "{objet:objet} devient une créature jusqu'à la fin du tour.", "702.122a", {"objet"}},
    {"attacher", "{objet:objet} est attaché à {cible:objet}.", "701.3a", {"objet", "cible"}},
    {"aura_seule", "{objet:objet} n'enchante plus rien : cimetière.", "704.5m", {"objet"}},
    {"detacher", "{objet:objet} est détaché.", "704.5n", {"objet"}},
    {"loyaute_epuisee", "{objet:objet} n'a plus de loyauté : cimetière.", "704.5i", {"objet"}},
    {"mettre_en_jeu", "{objet:objet} arrive sur le champ de bataille.", "110.2", {"objet"}},
    {"perdre_energie", "{joueur:joueur} perd {quantite} énergie.", "107.14", {"joueur", "quantite"}},
    {"contrer", "{objet:objet} est contré.", "701.6", {"objet"}},
    {"payer_mana", "{joueur:joueur} paie {quantite} mana.", "118.3", {"joueur", "quantite"}},
    {"meuler", "{joueur:joueur} meule {objet:objet}.", "701.17", {"joueur", "objet"}},
    {"melanger", "{joueur:joueur} mélange sa bibliothèque.", "701.24", {"joueur"}},
    {"controler", "{joueur:joueur} prend le contrôle de {objet:objet}.", "613.2", {"joueur", "objet"}},
    {"embleme", "{joueur:joueur} obtient un emblème ({source:objet}).", "114.1", {"joueur", "source"}},
    {"copier", "{objet:objet} est copié.", "707.10", {"objet"}},
    {"combattre", "{objet:objet} et {cible:objet} se battent.", "701.14", {"objet", "cible"}},
    {"retirer_marqueurs", "{objet:objet} perd {nombre} marqueur(s).", "122.1", {"objet", "nombre"}},
    {"vers_la_main", "{joueur:joueur} met {objet:objet} dans sa main.", "400.7", {"joueur", "objet"}},
    {"sur_la_bibliotheque", "{joueur:joueur} met {objet:objet} sur le dessus de sa bibliothèque.", "400.7", {"joueur", "objet"}},
    {"changer_cible", "{objet:objet} change de cible.", "115.7", {"objet"}},
    {"degats_prevenus", "Les dégâts de {source:objet} sont prévenus.", "615.1", {"source"}},
    {"choisir", "{joueur:joueur} choisit {objet:objet}.", "608.2d", {"joueur", "objet"}},
};

std::string cleDeLEvenement(int code) {
    if (code < 0 || code >= nombre_d_evenements) {
        return "?";
    }
    return gabarits[code].cle;
}

std::string regleDeLEvenement(int code) {
    if (code < 0 || code >= nombre_d_evenements) {
        return "";
    }
    return gabarits[code].regle;
}

std::vector<std::string> nomsDesValeurs(int code) {
    if (code < 0 || code >= nombre_d_evenements) {
        return {};
    }
    return gabarits[code].noms;
}

static int valeur(const Evenement& evenement, int rang) {
    int valeurs[] = {evenement.a, evenement.b, evenement.c, evenement.d};
    return valeurs[rang];
}

static std::string rendre(const Etat& etat, const Evenement& evenement, const std::string& genre, int v) {
    if (genre == "joueur") {
        return v >= 0 && v < etat.joueurs.size() ? etat.joueurs[v].nom : "?";
    }
    if (genre == "objet") {
        return v >= 0 && v < etat.objets.size() ? etat.objets[v].carte->nomAffiche : "?";
    }
    if (genre == "etape") {
        return nomDEtape(v);
    }
    if (genre == "mot_cle") {
        return nomDeMotCle(v);
    }
    if (genre == "couleur") {
        return nomDeCouleur(v);
    }
    if (genre == "refus") {
        return phraseDuRefus(v, evenement.b);
    }
    return std::to_string(v);
}

std::string phraseDeLEvenement(const Etat& etat, const Evenement& evenement) {
    if (evenement.code < 0 || evenement.code >= nombre_d_evenements) {
        return "Événement inconnu.";
    }
    const GabaritDEvenement& gabarit = gabarits[evenement.code];
    std::string modele = gabarit.phrase;
    std::string phrase;
    int i = 0;
    while (i < modele.size()) {
        int fin = modele.find('}', i);
        if (modele[i] != '{' || fin < 0) {
            phrase += modele[i];
            i++;
            continue;
        }
        std::string marque = modele.substr(i + 1, fin - i - 1);
        int deuxPoints = marque.find(':');
        std::string nom = deuxPoints < 0 ? marque : marque.substr(0, deuxPoints);
        std::string genre = deuxPoints < 0 ? "" : marque.substr(deuxPoints + 1);
        std::string rendu = "?";
        for (int rang = 0; rang < gabarit.noms.size(); rang++) {
            if (gabarit.noms[rang] == nom) {
                rendu = rendre(etat, evenement, genre, valeur(evenement, rang));
            }
        }
        phrase += rendu;
        i = fin + 1;
    }
    return phrase;
}
