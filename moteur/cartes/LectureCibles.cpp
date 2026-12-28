#include "cartes/LectureCibles.hpp"

#include <map>

#include "cartes/Traduction.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"

static const std::map<std::string, int> typesDeCible = {
    {"creature", type_creature},       {"artifact", type_artefact},        {"enchantment", type_enchantement},
    {"land", type_terrain},            {"planeswalker", type_planeswalker}, {"instant", type_ephemere},
    {"sorcery", type_rituel},          {"vehicle", type_vehicule},         {"artificer", type_artificier},
    {"dwarf", type_nain},              {"assembly-worker", type_ouvrier_specialise},
};

static const std::map<std::string, int> controleurs = {
    {" you control", controle_toi},
    {" you don't control", controle_adversaire},
    {" an opponent controls", controle_adversaire},
    {" your opponents control", controle_adversaire},
    {" defending player controls", controle_adversaire},
};

static const std::map<std::string, Critere> adjectifs = {
    {"nonland", {critere_type_interdit, type_terrain}},     {"nonartifact", {critere_type_interdit, type_artefact}},
    {"noncreature", {critere_type_interdit, type_creature}}, {"nontoken", {critere_pas_un_jeton, 0}},
    {"colorless", {critere_incolore, 0}},                   {"basic", {critere_type_requis, type_de_base}},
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

static bool lireCondition(std::string& texte, ExigenceDeCible& exigence) {
    int position = texte.find(" with ");
    if (position < 0) {
        return true;
    }
    std::string condition = texte.substr(position + 6);
    texte = texte.substr(0, position);
    if (condition == "no counters on them") {
        exigence.criteres.push_back({critere_sans_marqueur, 0});
        return true;
    }
    if (condition == "a +1/+1 counter on it") {
        exigence.criteres.push_back({critere_avec_marqueur, 0});
        return true;
    }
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

static void lireControleur(std::string& texte, ExigenceDeCible& exigence) {
    for (const std::pair<const std::string, int>& controle : controleurs) {
        if (enleverFin(texte, controle.first)) {
            exigence.controleur = controle.second;
        }
    }
}

// « from your graveyard », « spell »
static void lireZone(std::string& texte, ExigenceDeCible& exigence) {
    if (enleverFin(texte, " from your graveyard")) {
        exigence.controleur = controle_toi;
        exigence.criteres.push_back({critere_zone, zone_cimetiere});
    } else if (enleverFin(texte, " from a graveyard")) {
        exigence.criteres.push_back({critere_zone, zone_cimetiere});
    } else if (texte == "spell" || enleverFin(texte, " spell")) {
        exigence.criteres.push_back({critere_zone, zone_pile});
        if (texte == "spell") {
            texte = "permanent";
        }
    }
}

static void lireAdjectifs(std::string& texte, ExigenceDeCible& exigence) {
    bool lu = true;
    while (lu) {
        lu = false;
        for (const std::pair<const std::string, Critere>& adjectif : adjectifs) {
            if (enleverDebut(texte, adjectif.first + ", ") || enleverDebut(texte, adjectif.first + " ") || texte == adjectif.first) {
                exigence.criteres.push_back(adjectif.second);
                if (texte == adjectif.first) {
                    texte = "permanent";
                }
                lu = true;
            }
        }
    }
}

static std::string singulier(std::string nom) {
    if (nom == "sorceries") return "sorcery";
    if (nom == "dwarves") return "dwarf";
    enleverFin(nom, "s");
    return nom;
}

// « artifact, enchantment, or land » : un des types ; « artifact creature » : tous
static bool lireTypes(std::string texte, ExigenceDeCible& exigence) {
    bool carte = enleverFin(texte, " card") || enleverFin(texte, " cards") || texte == "card" || texte == "cards";
    if (texte == "permanent" || texte == "permanents") {
        if (carte) {
            exigence.criteres.push_back({critere_type_interdit, type_ephemere});
            exigence.criteres.push_back({critere_type_interdit, type_rituel});
        }
        return true;
    }
    if (texte == "card" || texte == "cards") {
        return true;
    }
    std::string separe;
    for (const std::string& morceau : decouper(texte, ", ")) {
        separe += (separe.empty() ? "" : " or ") + (commencePar(morceau, "or ") ? morceau.substr(3) : morceau);
    }
    for (const std::string& bout : decouper(separe, " or ")) {
        for (const std::string& nom : decouper(bout, " and ")) {
            std::vector<std::string> noms = mots(nom);
            if (noms.size() == 2 && typesDeCible.count(noms[0]) > 0) {
                exigence.criteres.push_back({critere_type_requis, typesDeCible.at(noms[0])});
                noms.erase(noms.begin());
            }
            if (noms.size() != 1 || typesDeCible.count(singulier(noms[0])) == 0) {
                return false;
            }
            exigence.types.push_back(typesDeCible.at(singulier(noms[0])));
        }
    }
    return true;
}

bool lireGroupe(const std::string& groupe, ExigenceDeCible& exigence) {
    std::string texte = groupe;
    lireControleur(texte, exigence);
    if (!lireCondition(texte, exigence)) {
        return false;
    }
    lireControleur(texte, exigence);
    lireZone(texte, exigence);
    if (enleverDebut(texte, "other ")) {
        exigence.autreQueLaSource = true;
    }
    exigence.attaquantOuBloqueur = enleverDebut(texte, "attacking or blocking ");
    exigence.attaquant = enleverDebut(texte, "attacking ");
    exigence.engage = enleverDebut(texte, "tapped ");
    lireAdjectifs(texte, exigence);
    return lireTypes(texte, exigence);
}

bool lireCible(const std::string& groupe, ExigenceDeCible& exigence) {
    if (groupe == "any target") {
        exigence.joueur = true;
        exigence.types = {type_creature, type_planeswalker};
        return true;
    }
    std::string texte = groupe;
    if (enleverDebut(texte, "up to one ")) {
        exigence.minimum = 0;
    } else if (enleverDebut(texte, "any number of ")) {
        exigence.minimum = 0;
        exigence.maximum = nombre_libre;
    } else if (enleverDebut(texte, "x ")) {
        exigence.minimum = nombre_x;
        exigence.maximum = nombre_x;
    }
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
    if (texte == "player or planeswalker") {
        exigence.joueur = true;
        exigence.types = {type_planeswalker};
        return true;
    }
    return lireGroupe(texte, exigence);
}
