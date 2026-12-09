#pragma once

#include <string>
#include <vector>

#include "magic/Carte.hpp"

namespace magic {

enum class GenreCible { Creature, Joueur, Planeswalker, Artefact, Enchantement, Terrain, Permanent, Sort, Ephemere, Rituel };  // Ephemere, Rituel : types de sort (« instant or sorcery spell »)

// Ce qu'un sort doit viser
struct Exigence {
    std::vector<GenreCible> genres;
    std::vector<GenreCible> exclus;       // « nonland permanent », « noncreature spell »
    std::vector<GenreCible> typesDuSort;  // « creature spell » : genres = {Sort}, typesDuSort = {Creature}
    int controleur = 0;  // 0 : n'importe qui, 1 : le lanceur, 2 : un adversaire
    bool differente = false;  // « two target creatures », « another target » : pas une cible déjà choisie
    // faux si le texte de la cible n'est pas entièrement compris : la carte est à écrire à la main
    bool comprise = true;
    std::string raison;
};



int nombreDeModes(const Carte& carte);
std::vector<Exigence> lireExigences(const Carte& carte, int mode);
std::vector<Exigence> lireExigencesDeLEffet(const std::string& effet);

// les raisons des cibles non comprises de la carte (tous ses modes), pour le rapport de couverture
std::vector<std::string> ciblesNonComprises(const Carte& carte);
std::vector<std::string> ciblesNonComprises(const std::vector<Exigence>& exigences);

}
