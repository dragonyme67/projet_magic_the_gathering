#pragma once

#include <string>
#include <vector>

#include "magic/Carte.hpp"
#include "magic/Cout.hpp"

namespace magic {

// ElementPile::capacite d'un pilotage (Crew), qui n'est pas lu dans le texte
const int kCapaciteEquipage = -2;

enum class GenreCapacite { Activee, Mana, Loyaute, Declenchee };

// Capacité lue dans une ligne du texte oracle ; `indice` = rang dans lireCapacites
struct Capacite {
    GenreCapacite genre = GenreCapacite::Activee;
    int indice = 0;
    std::string texte;   // la ligne, sans texte de rappel
    std::string effet;   // ce qui se passe, sans le coût ni la condition
    Cout cout;           // activée : coût ; sinon vide
    bool supportee = true;  // faux : le coût ou la condition n'est pas géré, la capacité n'est pas proposée
    int loyaute = 0;        // loyauté : variation (+1, −3)
    // déclenchée : entre, meurt, attaque, entretien_du_controleur, entretien_de_chacun,
    // fin_du_controleur, fin_de_chacun, lance_sort ; vide si la condition n'est pas gérée
    std::string declencheur;
    bool facultative = false;  // « you may »
    bool rituel = false;       // à la vitesse d'un rituel : phase principale, pile vide, son tour

    // mana qu'une capacité de mana peut produire (« Add {R}{G} », « Add one mana of any color »)
    std::vector<Mana> mana() const;
};

// Les capacités qui ne sont ni des mots-clés ni des effets statiques, dans l'ordre du texte
std::vector<Capacite> lireCapacites(const Carte& carte);

}
