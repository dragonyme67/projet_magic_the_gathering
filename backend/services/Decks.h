#pragma once

#include <json/json.h>

#include <string>
#include <vector>

#include "cartes/Chargement.hpp"

// decks fournis avec le projet (resources/deck_*.json, lecture seule) et decks importés (data/decks/<id>.json)
// fichier : {"nom": <texte, facultatif>, "cartes": [{"id": <id Scryfall>, "quantite": N}, ...]}
class Decks {
public:
    Decks();

    // [{id, nom, nombre, couleurs, importe}], fournis puis importés
    Json::Value lister() const;

    // contenu : fichier JSON du projet, ou liste texte « 4 Nom de carte » (Arena, Moxfield…), noms anglais ou français
    // false et erreur si une carte est introuvable ; deck : le résumé du deck enregistré
    bool importer(const std::string& nom, const std::string& contenu, Json::Value& deck, std::string& erreur) const;

    // std::invalid_argument si le deck n'existe pas
    std::vector<LigneDeDeck> lignes(const std::string& id) const;

    const std::string& base() const { return base_; }

private:
    std::string chemin(const std::string& id) const;    // "" si inconnu
    Json::Value resume(const std::string& id, bool importe) const;
    bool lireListe(const std::string& contenu, std::vector<LigneDeDeck>& lignes, std::string& erreur) const;
    std::string nouvelIdentifiant(const std::string& nom) const;

    std::string base_;
    std::string dossierFourni_;
    std::string dossierImporte_;
};
