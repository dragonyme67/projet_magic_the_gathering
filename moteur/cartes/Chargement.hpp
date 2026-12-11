#pragma once

#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include <json/json.h>
#include <sqlite3.h>

#include "cartes/Deck.hpp"

struct LigneDeDeck {
    std::string id;
    int quantite = 1;
};

// <dossierDecks>/<id>.json
Deck chargerDeck(const std::string& fichierBase, const std::string& dossierDecks, const std::string& id, const std::string& joueur);

bool identifiantValide(const std::string& id);
std::vector<LigneDeDeck> lireLignes(std::ifstream& flux, const std::string& id);
LigneDeDeck lireLigne(const Json::Value& carte, const std::string& id);

std::vector<std::shared_ptr<const Carte>> lireCartes(const std::string& fichierBase, const std::vector<LigneDeDeck>& lignes);
std::shared_ptr<const Carte> lireCarte(sqlite3_stmt* requete, const std::string& id);
Carte carteDeLaLigne(sqlite3_stmt* requete);
std::string colonne(sqlite3_stmt* requete, int numero);
int entier(const std::string& texte);
std::string affiche(const std::string& imprime, const std::string& anglais);
std::vector<std::string> lireListe(const std::string& json);
