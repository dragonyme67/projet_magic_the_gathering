#pragma once

#include <string>
#include <vector>

#include "magic/Carte.hpp"

namespace magic {

struct Hybride {
    Mana a = Mana::Incolore;
    Mana b = Mana::Incolore;
};


struct Cout {
    int generique = 0;
    std::vector<int> couleurs = std::vector<int>(kNbMana, 0);
    int x = 0;  // nombre de {X}
    std::vector<Hybride> hybrides;
    int energie = 0;
    bool engager = false;
    // faux si un symbole n'est pas géré ({W/P}, {2/W}, {Q}, {S}…) : il serait sinon payé gratuitement
    bool reconnu = true;
    std::vector<std::string> symbolesInconnus;

    int total(int valeurX) const;
};

Cout analyserCout(const std::string& texte);
bool payerCout(const std::vector<int>& reserve, const Cout& cout, int valeurX, std::vector<int>& depense, int& manque);
bool depenseValide(const std::vector<int>& reserve, const Cout& cout, int valeurX, const std::vector<int>& depense);

}
