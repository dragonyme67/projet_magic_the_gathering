#pragma once

#include <drogon/HttpController.h>

#include "services/JeuService.h"

class JeuController : public drogon::HttpController<JeuController>
{
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(JeuController::creer, "/api/jeu", drogon::Post);
    ADD_METHOD_TO(JeuController::etat, "/api/jeu", drogon::Get);
    ADD_METHOD_TO(JeuController::journal, "/api/jeu/journal", drogon::Get);
    ADD_METHOD_TO(JeuController::explication, "/api/jeu/explication", drogon::Get);
    ADD_METHOD_TO(JeuController::piocher, "/api/jeu/piocher", drogon::Post);
    ADD_METHOD_TO(JeuController::deplacer, "/api/jeu/deplacer", drogon::Post);
    ADD_METHOD_TO(JeuController::engager, "/api/jeu/engager", drogon::Post);
    ADD_METHOD_TO(JeuController::degager, "/api/jeu/degager", drogon::Post);
    ADD_METHOD_TO(JeuController::changerVie, "/api/jeu/vie", drogon::Post);
    ADD_METHOD_TO(JeuController::finDuTour, "/api/jeu/fin-du-tour", drogon::Post);
    ADD_METHOD_TO(JeuController::passerPriorite, "/api/jeu/passer-priorite", drogon::Post);
    ADD_METHOD_TO(JeuController::resoudre, "/api/jeu/resoudre", drogon::Post);
    ADD_METHOD_TO(JeuController::avancer, "/api/jeu/avancer", drogon::Post);
    ADD_METHOD_TO(JeuController::mulligan, "/api/jeu/mulligan", drogon::Post);
    ADD_METHOD_TO(JeuController::garderMain, "/api/jeu/garder-main", drogon::Post);
    ADD_METHOD_TO(JeuController::sauvegarde, "/api/jeu/sauvegarde", drogon::Get);
    ADD_METHOD_TO(JeuController::reprendre, "/api/jeu/reprendre", drogon::Post);
    ADD_METHOD_TO(JeuController::abandonner, "/api/jeu/abandonner", drogon::Post);
    ADD_METHOD_TO(JeuController::declarerAttaquants, "/api/jeu/attaquer", drogon::Post);
    ADD_METHOD_TO(JeuController::declarerBloqueurs, "/api/jeu/bloquer", drogon::Post);
    ADD_METHOD_TO(JeuController::repartirDegats, "/api/jeu/repartir-degats", drogon::Post);
    ADD_METHOD_TO(JeuController::piloter, "/api/jeu/piloter", drogon::Post);
    ADD_METHOD_TO(JeuController::activerCapacite, "/api/jeu/activer-capacite", drogon::Post);
    ADD_METHOD_TO(JeuController::cibles, "/api/jeu/cibles", drogon::Get);
    ADD_METHOD_TO(JeuController::choisir, "/api/jeu/choisir", drogon::Post);
    ADD_METHOD_TO(JeuController::lancerSort, "/api/jeu/lancer", drogon::Post);
    ADD_METHOD_TO(JeuController::empiler, "/api/jeu/empiler", drogon::Post);
    ADD_METHOD_TO(JeuController::jouerTerrain, "/api/jeu/jouer-terrain", drogon::Post);
    ADD_METHOD_TO(JeuController::activerCapaciteMana, "/api/jeu/mana", drogon::Post);
    METHOD_LIST_END

    void creer( const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void etat( const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void journal( const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void explication( const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void piocher( const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void deplacer( const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void engager( const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void degager( const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void changerVie( const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void finDuTour(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void passerPriorite(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void resoudre(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void avancer(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void mulligan(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void garderMain(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void sauvegarde(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void reprendre(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void abandonner(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void declarerAttaquants(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void declarerBloqueurs(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void repartirDegats(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void piloter(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void activerCapacite(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void cibles(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void choisir(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void lancerSort(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void empiler(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void jouerTerrain(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void activerCapaciteMana(const drogon::HttpRequestPtr &req,
        std::function<void(const drogon::HttpResponsePtr &)> &&callback);

private:
    drogon::HttpResponsePtr appliquer(magic::JoueurId joueur, const magic::Action &action);

    JeuService service_;
};
