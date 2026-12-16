#pragma once

#include <json/json.h>

#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "Decks.h"
#include "cartes/Deck.hpp"
#include "partie/Partie.hpp"

struct ReponseAction {
    bool accepte = false;
    Json::Value json;
};

class JeuService {
public:
    JeuService();

    // decks : identifiants (Decks::lister), un par joueur ; std::invalid_argument si l'un est inconnu
    Json::Value creer(unsigned graine, const std::vector<std::string>& decks);

    bool agir(const std::string& route, const Json::Value& corps, ReponseAction& reponse, std::string& erreur);

    bool sauvegarde(Json::Value& resultat);
    bool reprendre(const Json::Value& sauvegarde, Json::Value& resultat, std::string& erreur);

    // false si aucune partie
    bool etat(Json::Value& resultat);
    bool journal(Json::Value& resultat);
    bool explication(int id, Json::Value& resultat);
    // faits du joueur, règles CHR++ et faits liés à l'événement ; id = taille du journal : actions sans événement
    bool traces(int id, Json::Value& resultat);
    // pour chaque rang de cible du sort, les cibles légales
    bool cibles(int joueur, int objet, int mode, int capacite, Json::Value& resultat);

private:
    std::vector<Deck> chargerLesDecks(const std::vector<std::vector<LigneDeDeck>>& listes) const;

    std::mutex mutex_;
    Decks decks_;
    // listes de la partie en cours, gardées dans la sauvegarde : la reprise ne dépend pas des fichiers
    std::vector<std::vector<LigneDeDeck>> listes_;
    std::unique_ptr<Partie> partie_;
    unsigned graine_ = 0;
    Json::Value requetes_ = Json::Value(Json::arrayValue);
};
