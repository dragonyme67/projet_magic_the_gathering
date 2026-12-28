// en cours de lecture d'un texte normalisé ; partagé par LectureEffets et LectureActions
#pragma once

#include <string>
#include <vector>

#include "cartes/Effet.hpp"
#include "cartes/ExigenceDeCible.hpp"
#include "codes/Retenus.hpp"

struct Lecture {
    std::vector<Effet> effets;
    std::vector<ExigenceDeCible> cibles;
};

std::string remplacer(std::string texte, const std::string& ancien, const std::string& nouveau);

// « target creature », « this », « all other creatures » : sujet de l'effet, cible ajoutée au besoin
bool lireSujet(const std::string& texte, Lecture& lecture, Effet& effet);

// « return … to your hand », « search your library for … » : cartes hors du champ de bataille, pile, contrôle
bool lireAction(const std::string& texte, const std::string& verbe, int genre, Lecture& lecture);
bool lireActionSurCartes(const std::string& texte, Lecture& lecture);
bool lirePhraseFixe(const std::string& texte, Lecture& lecture);

// phrase entière, avant son découpage : recherche dans la bibliothèque
bool lireRecherche(const std::string& phrase, Lecture& lecture);

Effet unEffet(int genre, int quantite = 0, int sujet = sujet_controleur);
