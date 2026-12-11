#include "cartes/Cout.hpp"

#include <stdexcept>

#include "cartes/Traduction.hpp"

bool estUnNombre(const std::string& texte) {
    if (texte.empty()) {
        return false;
    }
    for (char c : texte) {
        if (c < '0' || c > '9') {
            return false;
        }
    }
    return true;
}

void ajouterSymbole(Cout& cout, const std::string& symbole) {
    int couleur = 0;
    if (symbole == "X") {
        cout.x++;
    } else if (estUnNombre(symbole)) {
        cout.generique += std::stoi(symbole);
    } else if (codeDeLaCouleur(symbole, couleur)) {
        cout.couleurs[couleur]++;
    } else {
        throw std::invalid_argument("symbole de coût inconnu : {" + symbole + "}");
    }
}

Cout lireCout(const std::string& texte) {
    Cout cout;
    std::string symbole;
    for (char c : texte) {
        if (c == '{') {
            symbole = "";
        } else if (c == '}') {
            ajouterSymbole(cout, symbole);
        } else {
            symbole += c;
        }
    }
    return cout;
}
