#include "DeckController.h"

static drogon::HttpResponsePtr erreur(drogon::HttpStatusCode code, const std::string& message) {
    Json::Value json;
    json["error"] = message;
    auto reponse = drogon::HttpResponse::newHttpJsonResponse(json);
    reponse->setStatusCode(code);
    return reponse;
}

void DeckController::lister(const drogon::HttpRequestPtr&, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        callback(drogon::HttpResponse::newHttpJsonResponse(decks_.lister()));
    } catch (const std::exception& e) {
        LOG_ERROR << e.what();
        callback(erreur(drogon::k500InternalServerError, "Erreur interne."));
    }
}

void DeckController::importer(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        const std::shared_ptr<Json::Value> corps = req->getJsonObject();
        if (!corps || !(*corps)["nom"].isString() || !(*corps)["contenu"].isString()) {
            callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"nom\": <texte>, \"contenu\": <texte>}"));
            return;
        }
        Json::Value deck;
        std::string message;
        if (!decks_.importer((*corps)["nom"].asString(), (*corps)["contenu"].asString(), deck, message)) {
            callback(erreur(drogon::k400BadRequest, message));
            return;
        }
        auto reponse = drogon::HttpResponse::newHttpJsonResponse(deck);
        reponse->setStatusCode(drogon::k201Created);
        callback(reponse);
    } catch (const std::exception& e) {
        LOG_ERROR << e.what();
        callback(erreur(drogon::k500InternalServerError, "Erreur interne."));
    }
}
