#pragma once

#include <string>
#include <vector>

#include "magic/Carte.hpp"

namespace magic {

struct Hybride {
    Mana a = Mana::Incolore;
    Mana b = Mana::Incolore;
};

// Coût lu dans un texte : « {2}{R} », « {X}{G} », « {T}, Pay {E}{E} »
struct Cout {
    int generique = 0;
    std::vector<int> couleurs = std::vector<int>(kNbMana, 0);
    int x = 0;  // nombre de {X}
    std::vector<Hybride> hybrides;
    int energie = 0;
    bool engager = false;  // {T}

    // mana à payer, énergie non comprise
    int total(int valeurX) const;
};

Cout analyserCout(const std::string& texte);

// `reserve` et `depense` sont indexés par Mana. Faux si la réserve ne suffit pas :
// `manque` est alors le nombre de mana qui manque
bool payerCout(const std::vector<int>& reserve, const Cout& cout, int valeurX, std::vector<int>& depense, int& manque);

// `depense` choisie par le joueur : paie-t-elle exactement ce coût, avec la réserve disponible ?
bool depenseValide(const std::vector<int>& reserve, const Cout& cout, int valeurX, const std::vector<int>& depense);

}
