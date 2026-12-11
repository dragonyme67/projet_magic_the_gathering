#include "cartes/LectureCibles.hpp"

#include <map>

#include "cartes/Traduction.hpp"
#include "codes/Types.hpp"

static const std::map<std::string, int> typesDeCible = {
    {"creature", type_creature},
    {"artifact", type_artefact},
    {"enchantment", type_enchantement},
    {"land", type_terrain},
    {"planeswalker", type_planeswalker},
};

static const std::map<std::string, int> controleurs = {
    {" you control", controle_toi},
    {" you don't control", controle_adversaire},
    {" an opponent controls", controle_adversaire},
    {" your opponents control", controle_adversaire},
};

static bool enleverDebut(std::string& texte, const std::string& debut) {
    if (!commencePar(texte, debut)) {
        return false;
    }
    texte = texte.substr(debut.size());
    return true;
}

static bool enleverFin(std::string& texte, const std::string& fin) {
    if (!finitPar(texte, fin)) {
        return false;
    }
    texte = texte.substr(0, texte.size() - fin.size());
    return true;
}

// « with power 3 or greater », « with mana value 4 or less », « with flying »
static bool lireCondition(std::string& texte, ExigenceDeCible& exigence) {
    int position = texte.find(" with ");
    if (position < 0) {
        return true;
    }
    std::string condition = texte.substr(position + 6);
    texte = texte.substr(0, position);
    std::vector<std::string> morceaux = mots(condition);
    if (morceaux.size() == 4 && morceaux[0] == "power" && morceaux[2] == "or" && morceaux[3] == "greater") {
        exigence.forceMinimum = lireNombre(morceaux[1]);
        return exigence.forceMinimum >= 0;
    }
    if (morceaux.size() == 5 && morceaux[0] == "mana" && morceaux[1] == "value" && morceaux[3] == "or" && morceaux[4] == "less") {
        exigence.valeurDeManaMaximum = lireNombre(morceaux[2]);
        return exigence.valeurDeManaMaximum >= 0;
    }
    return codeDuMotCle(condition, exigence.motCle);
}

// « creature », « artifact or enchantment », « artifact, enchantment, or land », « permanent »
static bool lireTypes(const std::string& texte, ExigenceDeCible& exigence) {
    if (texte == "permanent") {
        return true;
    }
    std::string liste = texte;
    std::string separe;
    for (const std::string& morceau : decouper(liste, ", ")) {
        separe += (separe.empty() ? "" : " or ") + (commencePar(morceau, "or ") ? morceau.substr(3) : morceau);
    }
    for (const std::string& nom : decouper(separe, " or ")) {
        if (typesDeCible.count(nom) == 0) {
            return false;
        }
        exigence.types.push_back(typesDeCible.at(nom));
    }
    return true;
}

bool lireCible(const std::string& groupe, ExigenceDeCible& exigence) {
    if (groupe == "any target") {
        exigence.joueur = true;
        exigence.types = {type_creature, type_planeswalker};
        return true;
    }
    std::string texte = groupe;
    exigence.autreQueLaSource = enleverDebut(texte, "another ");
    if (!enleverDebut(texte, "target ")) {
        return false;
    }
    if (texte == "player" || texte == "opponent") {
        exigence.objet = false;
        exigence.joueur = true;
        exigence.controleur = texte == "opponent" ? controle_adversaire : controle_tous;
        return true;
    }
    for (const std::pair<const std::string, int>& controle : controleurs) {
        if (enleverFin(texte, controle.first)) {
            exigence.controleur = controle.second;
        }
    }
    if (!lireCondition(texte, exigence)) {
        return false;
    }
    exigence.attaquantOuBloqueur = enleverDebut(texte, "attacking or blocking ");
    exigence.attaquant = enleverDebut(texte, "attacking ");
    exigence.engage = enleverDebut(texte, "tapped ");
    return lireTypes(texte, exigence);
}
