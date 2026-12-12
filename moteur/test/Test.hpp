#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cartes/Carte.hpp"
#include "etat/Etat.hpp"
#include "store/Relecture.hpp"

void verifier(bool condition, const std::string& message);

std::shared_ptr<const Carte> fabriquerCreature(int force, int endurance, const std::vector<int>& motsCles);
// types et coût imprimé, ex. "{1}{W}{W}" ; 0/0
std::shared_ptr<const Carte> fabriquerCarte(const std::vector<int>& types, const std::string& cout);

// texte oracle lu comme au chargement ; nom pour « Nom deals … »
std::shared_ptr<const Carte> fabriquerSort(int type, const std::string& cout, const std::string& texte, const std::string& nom = "Sort");

// carte de Kaladesh lue dans data/database.sqlite (tests lancés depuis la racine), par nom anglais
std::shared_ptr<const Carte> carteDuSet(const std::string& nom);

// Plaine : {T}: Add {W}
std::shared_ptr<const Carte> fabriquerTerrain();

// Alice (0) et Bob (1), tour 1, aucun objet
Etat etatDeDepart();

// propriétaire et contrôleur : joueur ; position : après objets déjà dans zone ; renvoie id
int ajouterObjet(Etat& etat, std::shared_ptr<const Carte> carte, int joueur, int zone);

// projection puis relecture, sans demande
Relecture projeterPuisRelire(const Etat& etat);
