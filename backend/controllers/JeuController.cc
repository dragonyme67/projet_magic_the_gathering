#include "JeuController.h"

#include <sstream>

static drogon::HttpResponsePtr erreur(drogon::HttpStatusCode code, const std::string& message) {
    Json::Value json;
    json["error"] = message;
    auto reponse = drogon::HttpResponse::newHttpJsonResponse(json);
    reponse->setStatusCode(code);
    return reponse;
}

// détail dans les logs seulement
static drogon::HttpResponsePtr erreurInterne(const std::exception& e) {
    LOG_ERROR << e.what();
    return erreur(drogon::k500InternalServerError, "Erreur interne.");
}

static drogon::HttpResponsePtr aucunePartie() {
    return erreur(drogon::k404NotFound, "Aucune partie en cours.");
}

static bool lireEntierRequete(const drogon::HttpRequestPtr& req, const char* cle, int& valeur) {
    const std::string texte = req->getParameter(cle);
    if (texte.empty()) return false;
    std::istringstream flux(texte);
    char reste;
    return (flux >> valeur) && !(flux >> reste);
}

void JeuController::creer(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        int graine = 0;
        lireEntierRequete(req, "graine", graine);
        // ?deck1=<id>&deck2=<id> : absents, les decks par défaut
        const std::vector<std::string> decks = {req->getParameter("deck1"), req->getParameter("deck2")};
        auto reponse = drogon::HttpResponse::newHttpJsonResponse(service_.creer(graine, decks));
        reponse->setStatusCode(drogon::k201Created);
        callback(reponse);
    } catch (const std::invalid_argument& e) {
        callback(erreur(drogon::k400BadRequest, e.what()));
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::etat(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        Json::Value json;
        callback(service_.etat(json) ? drogon::HttpResponse::newHttpJsonResponse(json) : aucunePartie());
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::journal(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        Json::Value json;
        callback(service_.journal(json) ? drogon::HttpResponse::newHttpJsonResponse(json) : aucunePartie());
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::explication(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        int id = 0;
        if (!lireEntierRequete(req, "id", id)) {
            callback(erreur(drogon::k400BadRequest, "Paramètre attendu : ?id=<entier>"));
            return;
        }
        Json::Value json;
        callback(service_.explication(id, json) ? drogon::HttpResponse::newHttpJsonResponse(json) : aucunePartie());
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::traces(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        int id = 0;
        if (!lireEntierRequete(req, "id", id)) {
            callback(erreur(drogon::k400BadRequest, "Paramètre attendu : ?id=<entier>"));
            return;
        }
        Json::Value json;
        callback(service_.traces(id, json) ? drogon::HttpResponse::newHttpJsonResponse(json) : aucunePartie());
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::cibles(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    int joueur = 0;
    int objet = 0;
    if (!lireEntierRequete(req, "joueur", joueur) || !lireEntierRequete(req, "objet", objet)) {
        callback(erreur(drogon::k400BadRequest, "Paramètres attendus : ?joueur=<entier>&objet=<entier>[&mode=<entier>]"));
        return;
    }
    int capacite = -1;
    int mode = 0;
    lireEntierRequete(req, "capacite", capacite);
    lireEntierRequete(req, "mode", mode);
    try {
        Json::Value json;
        callback(service_.cibles(joueur, objet, mode, capacite, json) ? drogon::HttpResponse::newHttpJsonResponse(json) : aucunePartie());
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::sauvegarde(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        Json::Value json;
        callback(service_.sauvegarde(json) ? drogon::HttpResponse::newHttpJsonResponse(json) : aucunePartie());
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::reprendre(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        const std::shared_ptr<Json::Value> corps = req->getJsonObject();
        if (!corps) {
            callback(erreur(drogon::k400BadRequest, "Corps attendu : une sauvegarde obtenue par GET /api/jeu/sauvegarde"));
            return;
        }
        Json::Value json;
        std::string message;
        if (!service_.reprendre(*corps, json, message)) {
            callback(erreur(drogon::k400BadRequest, message));
            return;
        }
        callback(drogon::HttpResponse::newHttpJsonResponse(json));
    } catch (const std::invalid_argument& e) {
        callback(erreur(drogon::k400BadRequest, e.what()));
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::agir(const std::string& route, const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>& callback) {
    try {
        const std::shared_ptr<Json::Value> corps = req->getJsonObject();
        ReponseAction reponse;
        std::string message;
        if (!service_.agir(route, corps ? *corps : Json::Value(Json::objectValue), reponse, message)) {
            callback(aucunePartie());
            return;
        }
        if (!message.empty()) {
            callback(erreur(drogon::k400BadRequest, message));
            return;
        }
        auto http = drogon::HttpResponse::newHttpJsonResponse(reponse.json);
        if (!reponse.accepte) http->setStatusCode(drogon::k409Conflict);
        callback(http);
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::piocher(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("piocher", req, callback);
}

void JeuController::deplacer(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("deplacer", req, callback);
}

void JeuController::engager(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("engager", req, callback);
}

void JeuController::degager(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("degager", req, callback);
}

void JeuController::changerVie(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("vie", req, callback);
}

void JeuController::finDuTour(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("fin-du-tour", req, callback);
}

void JeuController::passerPriorite(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("passer-priorite", req, callback);
}

void JeuController::resoudre(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("resoudre", req, callback);
}

void JeuController::avancer(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("avancer", req, callback);
}

void JeuController::mulligan(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("mulligan", req, callback);
}

void JeuController::garderMain(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("garder-main", req, callback);
}

void JeuController::abandonner(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("abandonner", req, callback);
}

void JeuController::declarerAttaquants(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("attaquer", req, callback);
}

void JeuController::declarerBloqueurs(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("bloquer", req, callback);
}

void JeuController::repartirDegats(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("repartir-degats", req, callback);
}

void JeuController::piloter(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("piloter", req, callback);
}

void JeuController::activerCapacite(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("activer-capacite", req, callback);
}

void JeuController::choisir(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("choisir", req, callback);
}

void JeuController::lancerSort(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("lancer", req, callback);
}

void JeuController::empiler(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("empiler", req, callback);
}

void JeuController::jouerTerrain(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("jouer-terrain", req, callback);
}

void JeuController::activerCapaciteMana(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    agir("mana", req, callback);
}
