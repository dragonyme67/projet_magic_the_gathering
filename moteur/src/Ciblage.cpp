#include "magic/Ciblage.hpp"

namespace magic {

static std::string minuscules(std::string texte) {
    const int taille = texte.size();
    for (int i = 0; i < taille; ++i) {
        if (texte[i] >= 'A' && texte[i] <= 'Z') texte[i] = texte[i] - 'A' + 'a';
    }
    return texte;
}

static bool commencePar(const std::string& texte, int debut, const std::string& motif) {
    return texte.substr(debut, motif.size()) == motif;
}

// un seul « • » compte pour 3 octets en UTF-8
static const std::string kPuce = "•";

int nombreDeModes(const Carte& carte) {
    int nombre = 0;
    const int taille = carte.texteOracle.size();
    for (int i = 0; i < taille; ++i) {
        if (commencePar(carte.texteOracle, i, kPuce)) ++nombre;
    }
    return nombre;
}

// texte du mode choisi, ou texte entier
static std::string texteDuMode(const Carte& carte, int mode) {
    if (nombreDeModes(carte) == 0) return carte.texteOracle;

    int numero = -1;
    int debut = 0;
    const int taille = carte.texteOracle.size();
    for (int i = 0; i <= taille; ++i) {
        const bool puce = i < taille && commencePar(carte.texteOracle, i, kPuce);
        if (i < taille && !puce) continue;
        if (numero == mode) return carte.texteOracle.substr(debut, i - debut);
        debut = i + kPuce.size();
        ++numero;
    }
    return "";
}

struct Formule {
    const char* texte;
    GenreCible genres[3];
    int nbGenres;
    int controleur;
};

// la plus longue formule d'abord
static const Formule kFormules[] = {
    {"creature or planeswalker", {GenreCible::Creature, GenreCible::Planeswalker}, 2, 0},
    {"player or planeswalker", {GenreCible::Joueur, GenreCible::Planeswalker}, 2, 0},
    {"creature you control", {GenreCible::Creature}, 1, 1},
    {"creature you don't control", {GenreCible::Creature}, 1, 2},
    {"creature an opponent controls", {GenreCible::Creature}, 1, 2},
    {"creature", {GenreCible::Creature}, 1, 0},
    {"opponent", {GenreCible::Joueur}, 1, 2},
    {"player", {GenreCible::Joueur}, 1, 0},
    {"artifact", {GenreCible::Artefact}, 1, 0},
    {"planeswalker", {GenreCible::Planeswalker}, 1, 0},
    {"land", {GenreCible::Terrain}, 1, 0},
    {"permanent", {GenreCible::Permanent}, 1, 0},
    {"spell", {GenreCible::Sort}, 1, 0},
};

static bool lireFormule(const std::string& texte, int debut, Exigence& exigence) {
    for (const Formule& formule : kFormules) {
        if (!commencePar(texte, debut, formule.texte)) continue;
        exigence.genres.clear();
        for (int i = 0; i < formule.nbGenres; ++i) exigence.genres.push_back(formule.genres[i]);
        exigence.controleur = formule.controleur;
        return true;
    }
    return false;
}

static std::vector<Exigence> exigencesDuTexte(const std::string& brut, bool aura, bool ephemere) {
    std::vector<Exigence> exigences;
    const std::string texte = minuscules(brut);
    const int taille = texte.size();
    for (int i = 0; i < taille; ++i) {
        Exigence exigence;
        if (aura && commencePar(texte, i, "enchant ") && lireFormule(texte, i + 8, exigence)) {
            exigences.push_back(exigence);
            break;
        }
        if (!ephemere) continue;
        if (commencePar(texte, i, "any target")) {
            exigence.genres = {GenreCible::Creature, GenreCible::Planeswalker, GenreCible::Joueur};
            exigences.push_back(exigence);
            i += 9;
        } else if (commencePar(texte, i, "target ") && lireFormule(texte, i + 7, exigence)) {
            exigences.push_back(exigence);
            i += 6;
        }
    }
    return exigences;
}

std::vector<Exigence> lireExigences(const Carte& carte, int mode) {
    const bool aura = carte.ligneType.find("Aura") != std::string::npos;  // npos = introuvable
    const bool ephemere = carte.ligneType.find("Instant") != std::string::npos || carte.ligneType.find("Sorcery") != std::string::npos;
    if (!aura && !ephemere) return std::vector<Exigence>();
    return exigencesDuTexte(texteDuMode(carte, mode), aura, ephemere);
}

std::vector<Exigence> lireExigencesDeLEffet(const std::string& effet) {
    return exigencesDuTexte(effet, false, true);
}

}
