#include "magic/Carte.hpp"

namespace magic {

static std::string minuscules(std::string texte) {
    const int taille = texte.size();
    for (int i = 0; i < taille; ++i) {
        if (texte[i] >= 'A' && texte[i] <= 'Z') texte[i] = texte[i] - 'A' + 'a';
    }
    return texte;
}

// lignes du texte oracle
static std::vector<std::string> lignes(const std::string& texte) {
    std::vector<std::string> resultat;
    std::string courante;
    for (char c : texte) {
        if (c == '\n') {
            resultat.push_back(courante);
            courante.clear();
        } else {
            courante += c;
        }
    }
    resultat.push_back(courante);
    return resultat;
}

const char* symboleMana(Mana mana) {
    switch (mana) {
        case Mana::Blanc:    return "W";
        case Mana::Bleu:     return "U";
        case Mana::Noir:     return "B";
        case Mana::Rouge:    return "R";
        case Mana::Vert:     return "G";
        case Mana::Incolore: return "C";
        case Mana::Nombre:   break;
    }
    return "?";
}

bool manaDepuisSymbole(const std::string& symbole, Mana& mana) {
    for (int i = 0; i < kNbMana; ++i) {
        if (symbole == symboleMana(static_cast<Mana>(i))) {
            mana = static_cast<Mana>(i);
            return true;
        }
    }
    return false;
}

// Premier « {T}: Add {X} or {Y}. » du texte oracle ; le reste (énergie...) est ignoré
std::vector<Mana> Carte::manaProductible() const {
    const std::string motif = "{T}: Add ";
    std::vector<Mana> resultat;

    const int taille = texteOracle.size();
    const int tailleMotif = motif.size();
    for (int debut = 0; debut + tailleMotif <= taille; ++debut) {
        if (texteOracle.substr(debut, tailleMotif) != motif) continue;

        int i = debut + tailleMotif;
        while (i < taille && texteOracle[i] != '.') {
            Mana mana = Mana::Nombre;
            if (texteOracle[i] == '{' && i + 2 < taille && manaDepuisSymbole(texteOracle.substr(i + 1, 1), mana)) {
                resultat.push_back(mana);
            }
            ++i;
        }
        return resultat;
    }
    return resultat;
}

}

namespace magic {

// ligne sans son texte de rappel entre parenthèses
static std::string sansRappel(const std::string& ligne) {
    const int taille = ligne.size();
    int fin = taille;
    for (int i = 0; i < taille; ++i) {
        if (ligne[i] == '(') {
            fin = i;
            break;
        }
    }
    while (fin > 0 && ligne[fin - 1] == ' ') --fin;
    return ligne.substr(0, fin);
}

bool Carte::aMotCle(const std::string& mot) const {
    const std::string voulu = minuscules(mot);
    for (const std::string& connu : motsCles) {
        if (minuscules(connu) == voulu) return true;
    }
    for (const std::string& ligne : lignes(texteOracle)) {
        const std::string bas = minuscules(sansRappel(ligne));
        const int taille = bas.size();
        int debut = 0;
        for (int i = 0; i <= taille; ++i) {
            if (i < taille && bas[i] != ',') continue;
            int a = debut;
            while (a < i && bas[a] == ' ') ++a;
            if (bas.substr(a, i - a) == voulu) return true;
            debut = i + 1;
        }
    }
    return false;
}

int Carte::valeurMotCle(const std::string& mot) const {
    const std::string debut = minuscules(mot) + " ";
    for (const std::string& ligne : lignes(texteOracle)) {
        const std::string bas = minuscules(ligne);
        if (bas.substr(0, debut.size()) != debut) continue;
        int i = debut.size();
        if (i < static_cast<int>(bas.size()) && bas[i] == '{') ++i;
        if (i < static_cast<int>(bas.size()) && bas[i] >= '0' && bas[i] <= '9') return std::stoi(bas.substr(i));
    }
    return -1;
}

}
