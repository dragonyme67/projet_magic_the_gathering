#pragma once

#include <string>
#include <vector>

#include "magic/Carte.hpp"
#include "magic/Cout.hpp"

namespace magic {

const int kCapaciteEquipage = -2;

enum class GenreCapacite { Activee, Mana, Loyaute, Declenchee };


struct Capacite {
    GenreCapacite genre = GenreCapacite::Activee;
    int indice = 0;
    std::string texte;
    std::string effet;
    Cout cout;
    bool supportee = true;
    std::string raison;  // pourquoi elle n'est pas supportée (rapport de couverture)
    int loyaute = 0;  // planeswalker uniquement
    // déclenchée : entre, meurt, attaque, entretien_du_controleur, entretien_de_chacun, fin_du_controleur, fin_de_chacun, lance_sort ; vide si la condition n'est pas gérée
    std::string declencheur;
    bool facultative = false;
    bool rituel = false;

    // mana qu'une capacité de mana peut produire 
    std::vector<Mana> mana() const;
};

std::vector<Capacite> lireCapacites(const Carte& carte);

}
