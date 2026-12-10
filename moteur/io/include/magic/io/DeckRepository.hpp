#pragma once

#include <map>
#include <string>
#include <vector>

#include "magic/Carte.hpp"

namespace magic {

// Decks JSON + cartes SQLite, mis en cache. Pas thread-safe
class DeckRepository {
public:
    DeckRepository(std::string dossierDecks, std::string baseSqlite);

    // invalid_argument : id invalide ou deck inconnu ; runtime_error : lecture impossible
    Deck charger(const std::string& id, const std::string& joueur);

    // une carte par oracle_id (une seule impression), triées par nom, sans les jetons
    std::vector<Carte> toutesLesCartes();

    // jetons des sets « tkld »… : toutes leurs illustrations
    std::vector<Carte> jetons();

private:
    std::string dossier_;
    std::string base_;
    std::map<std::string, std::vector<Carte>> cache_;
};

}
