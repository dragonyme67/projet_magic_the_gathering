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

    // graine 0 : tirée de l'heure. Un deck invalide : std::invalid_argument avec l'explication
    Json::Value creer(unsigned graine);

    // une route d'action (« lancer », « avancer »…) ; false si aucune partie ;
    // erreur non vide : corps invalide, rien n'est joué. Refus du moteur : reponse.accepte == false
    bool agir(const std::string& route, const Json::Value& corps, ReponseAction& reponse, std::string& erreur);

    // sauvegarde : graine et requêtes jouées, rejouées par reprendre ; false si aucune partie
    bool sauvegarde(Json::Value& resultat);
    // false avec l'explication si la sauvegarde est invalide ; la partie en cours n'est alors pas touchée
    bool reprendre(const Json::Value& sauvegarde, Json::Value& resultat, std::string& erreur);

    // false si aucune partie
    bool etat(Json::Value& resultat);
    bool journal(Json::Value& resultat);
    // chaîne de causes de l'événement, de la cause initiale à l'événement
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
    Json::Value requetes_ = Json::Value(Json::arrayValue);   // [{"route": …, "corps": …}]
};
