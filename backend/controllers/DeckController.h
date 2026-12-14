#pragma once

#include <drogon/HttpController.h>

#include "services/Decks.h"

class DeckController : public drogon::HttpController<DeckController>
{
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(DeckController::lister, "/api/decks", drogon::Get);
    ADD_METHOD_TO(DeckController::importer, "/api/decks", drogon::Post);
    METHOD_LIST_END

    // [{id, nom, nombre, couleurs, importe}]
    void lister(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    // corps : {"nom": <texte>, "contenu": <liste « 4 Nom » ou fichier JSON du projet>} ; 201 et le résumé du deck
    void importer(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    Decks decks_;
};
