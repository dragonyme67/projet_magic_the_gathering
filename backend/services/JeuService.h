#pragma once

#include <json/json.h>

#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "cartes/Deck.hpp"
#include "partie/Partie.hpp"

struct ReponseAction {
    bool accepte = false;
    Json::Value json;
};

class JeuService {
public:
    JeuService();

    Json::Value creer(unsigned graine);

    bool agir(const std::string& route, const Json::Value& corps, ReponseAction& reponse, std::string& erreur);

    bool sauvegarde(Json::Value& resultat);
    bool reprendre(const Json::Value& sauvegarde, Json::Value& resultat, std::string& erreur);

    // false si aucune partie
    bool etat(Json::Value& resultat);
    bool journal(Json::Value& resultat);
    bool explication(int id, Json::Value& resultat);
    // pour chaque rang de cible du sort, les cibles légales
    bool cibles(int joueur, int objet, int mode, int capacite, Json::Value& resultat);

private:
    std::vector<Deck> chargerLesDecks();

    std::mutex mutex_;
    std::string base_;
    std::string dossierDecks_;
    std::unique_ptr<Partie> partie_;
    unsigned graine_ = 0;
    Json::Value requetes_ = Json::Value(Json::arrayValue);
};
