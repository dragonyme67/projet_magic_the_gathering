#pragma once

#include "etat/Etat.hpp"

class REGLES;                



void projeter(const Etat& etat, REGLES& store);
void projeterPartie(const Etat& etat, REGLES& store);
void projeterJoueur(const Etat& etat, int joueur, REGLES& store);
void projeterObjet(const Objet& objet, REGLES& store);
void projeterCarte(const Objet& objet, REGLES& store);
void projeterCriteres(int objet, int capacite, int rang, const ExigenceDeCible& exigence, REGLES& store);
void projeterCouts(int objet, int capacite, const std::vector<CoutAChoisir>& couts, REGLES& store);
void projeterExigences(int objet, int capacite, const std::vector<ExigenceDeCible>& exigences, REGLES& store);
int valeurDeMana(const Cout& cout);
void projeterPile(const Etat& etat, REGLES& store);
void projeterCombat(const Etat& etat, REGLES& store);
void projeterEffetsContinus(const Etat& etat, REGLES& store);
void projeterChoix(const ChoixEnAttente& choix, REGLES& store);
void projeterJetons(const Etat& etat, REGLES& store);
void projeterEffets(int objet, int capacite, const std::vector<Effet>& effets, REGLES& store);
