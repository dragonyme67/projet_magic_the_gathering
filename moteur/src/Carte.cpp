#include "magic/Carte.hpp"

namespace magic {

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
