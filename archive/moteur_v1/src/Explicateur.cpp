#include "magic/Explicateur.hpp"

#include "Libelles.hpp"

namespace magic {

// -1 si la règle n'a pas de gabarit
static int trouver(const std::string& regle) {
    for (int i = 0; i < kNbLibelles; ++i) {
        if (regle == kLibelles[i].regle) return i;
    }
    return -1;
}

static const char* nomDeMana(int mana) {
    if (mana < 0 || mana >= kNbMana) return "?";
    return symboleMana(static_cast<Mana>(mana));
}

// genre vide = simple entier
static std::string valeur(const Etat& etat, const std::string& genre, int v) {
    if (genre == "joueur") return etat.joueurValide(v) ? etat.joueurs[v].nom : "?";
    if (genre == "objet") return etat.objetValide(v) ? etat.objets[v].carte->nomAffiche() : "?";
    if (genre == "zone") return v >= 0 && v < kNbZones ? nomZone(static_cast<Zone>(v)) : "?";
    if (genre == "phase") return nomPhase(static_cast<Phase>(v));
    if (genre == "etape") return nomEtape(static_cast<Etape>(v));
    if (genre == "mana") return std::string("{") + nomDeMana(v) + "}";
    return std::to_string(v);
}

static std::string rendre(const Etat& etat, const std::string& libelle, const std::map<std::string, int>& parametres) {
    std::string texte;
    const int taille = libelle.size();
    int i = 0;
    while (i < taille) {
        if (libelle[i] != '{') {
            texte += libelle[i];
            ++i;
            continue;
        }

        int fin = i + 1;
        while (fin < taille && libelle[fin] != '}') ++fin;
        const std::string marque = libelle.substr(i + 1, fin - i - 1);

        std::string cle = marque;
        std::string genre;
        const int taille_marque = marque.size();
        for (int j = 0; j < taille_marque; ++j) {
            if (marque[j] == ':') {
                cle = marque.substr(0, j);
                genre = marque.substr(j + 1);
                break;
            }
        }

        if (parametres.count(cle) == 0) texte += "?";
        else texte += valeur(etat, genre, parametres.at(cle));
        i = fin + 1;
    }
    return texte;
}

bool Explicateur::aUnLibelle(const std::string& regle) {
    return trouver(regle) >= 0;
}

std::vector<std::string> Explicateur::reglesDecrites() {
    std::vector<std::string> noms;
    for (int i = 0; i < kNbLibelles; ++i) noms.push_back(kLibelles[i].regle);
    return noms;
}

std::string Explicateur::phrase(const Etat& etat, const Evenement& evenement) {
    const int rang = trouver(evenement.regle);
    if (rang < 0) return "Événement sans gabarit : " + evenement.regle + ".";
    return rendre(etat, kLibelles[rang].texte, evenement.parametres);
}

std::string Explicateur::texte(const std::string& regle) {
    const int rang = trouver(regle);
    if (rang < 0) return "Règle sans gabarit : " + regle + ".";
    return kLibelles[rang].texte;
}

std::string Explicateur::cr(const std::string& regle) {
    const int rang = trouver(regle);
    return rang < 0 ? "" : kLibelles[rang].cr;
}

std::vector<int> Explicateur::chaine(const std::vector<Evenement>& evenements, int id) {
    std::vector<int> remontee;
    const int taille = evenements.size();
    while (id >= 0 && id < taille && remontee.size() <= evenements.size()) {
        remontee.push_back(id);
        id = evenements[id].cause;
    }

    std::vector<int> ordre;
    for (int i = static_cast<int>(remontee.size()) - 1; i >= 0; --i) ordre.push_back(remontee[i]);
    return ordre;
}

std::string Explicateur::explication(const std::vector<Evenement>& evenements, int id) {
    std::string texte;
    for (int cause : chaine(evenements, id)) {
        if (!texte.empty()) texte += " → ";
        texte += evenements[cause].texte;
    }
    return texte;
}

}
