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

// false si le champ est absent ou n'est pas un entier
static bool lireEntier(const drogon::HttpRequestPtr& req, const char* cle, int& valeur) {
    const std::shared_ptr<Json::Value> corps = req->getJsonObject();
    if (!corps || !corps->isObject()) return false;

    const Json::Value& json = *corps;
    if (!json[cle].isInt()) return false;
    valeur = json[cle].asInt();
    return true;
}

// false si le paramètre d'URL est absent ou n'est pas un entier
static bool lireEntierRequete(const drogon::HttpRequestPtr& req, const char* cle, int& valeur) {
    const std::string texte = req->getParameter(cle);
    if (texte.empty()) return false;
    std::istringstream flux(texte);
    char reste;
    return (flux >> valeur) && !(flux >> reste);
}

// false si le champ est absent ou n'est pas un texte
static bool lireTexte(const drogon::HttpRequestPtr& req, const char* cle, std::string& valeur) {
    const std::shared_ptr<Json::Value> corps = req->getJsonObject();
    if (!corps || !corps->isObject()) return false;

    const Json::Value& json = *corps;
    if (!json[cle].isString()) return false;
    valeur = json[cle].asString();
    return true;
}

void JeuController::creer( const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        const bool bac = req->getParameter("bac") == "1";
        const bool rapide = req->getParameter("complet") != "1";
        int graine = 0;
        lireEntierRequete(req, "graine", graine);
        auto reponse = drogon::HttpResponse::newHttpJsonResponse(service_.creer(bac, rapide, graine));
        reponse->setStatusCode(drogon::k201Created);
        callback(reponse);
    } catch (const std::invalid_argument& e) {
        callback(erreur(drogon::k400BadRequest, e.what()));
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::etat(
    const drogon::HttpRequestPtr&,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    try {
        Json::Value json;
        if (!service_.etat(json)) {
            callback(erreur(drogon::k404NotFound, "Aucune partie en cours."));
            return;
        }
        callback(drogon::HttpResponse::newHttpJsonResponse(json));
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::journal(
    const drogon::HttpRequestPtr&,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    try {
        Json::Value json;
        if (!service_.journal(json)) {
            callback(erreur(drogon::k404NotFound, "Aucune partie en cours."));
            return;
        }
        callback(drogon::HttpResponse::newHttpJsonResponse(json));
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::explication(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    try {
        int id = 0;
        if (!lireEntierRequete(req, "id", id)) {
            callback(erreur(drogon::k400BadRequest, "Paramètre attendu : ?id=<entier>"));
            return;
        }
        Json::Value json;
        if (!service_.explication(id, json)) {
            callback(erreur(drogon::k404NotFound, "Aucune partie en cours."));
            return;
        }
        callback(drogon::HttpResponse::newHttpJsonResponse(json));
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::piocher(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    if (!lireEntier(req, "joueur", joueur)) {
        callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"joueur\": <entier>}"));
        return;
    }
    callback(appliquer(joueur, magic::Action::piocher()));
}

void JeuController::deplacer(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    int objet = 0;
    std::string cle;
    magic::Zone zone = magic::Zone::Main;
    if (!lireEntier(req, "joueur", joueur) || !lireEntier(req, "objet", objet) ||
        !lireTexte(req, "zone", cle) || !zoneDepuisCle(cle, zone)) {
        callback(erreur(drogon::k400BadRequest,
                        "Corps attendu : {\"joueur\": <entier>, \"objet\": <entier>, "
                        "\"zone\": \"bibliotheque|main|champ_de_bataille|cimetiere|exil\"}"));
        return;
    }
    callback(appliquer(joueur, magic::Action::deplacer(objet, zone)));
}

void JeuController::engager(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    int objet = 0;
    if (!lireEntier(req, "joueur", joueur) || !lireEntier(req, "objet", objet)) {
        callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"joueur\": <entier>, \"objet\": <entier>}"));
        return;
    }
    callback(appliquer(joueur, magic::Action::engager(objet)));
}

void JeuController::activerCapaciteMana(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    int objet = 0;
    std::string symbole;
    magic::Mana mana = magic::Mana::Nombre;
    if (!lireEntier(req, "joueur", joueur) || !lireEntier(req, "objet", objet) ||
        (lireTexte(req, "mana", symbole) && !magic::manaDepuisSymbole(symbole, mana))) {
        callback(erreur(drogon::k400BadRequest,
                        "Corps attendu : {\"joueur\": <entier>, \"objet\": <entier>, \"mana\": \"W|U|B|R|G|C\" (facultatif)}"));
        return;
    }
    int capacite = 0;
    lireEntier(req, "capacite", capacite);
    callback(appliquer(joueur, magic::Action::activerCapaciteMana(objet, mana, capacite)));
}

void JeuController::degager(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    int objet = 0;
    if (!lireEntier(req, "joueur", joueur) || !lireEntier(req, "objet", objet)) {
        callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"joueur\": <entier>, \"objet\": <entier>}"));
        return;
    }
    callback(appliquer(joueur, magic::Action::degager(objet)));
}

void JeuController::changerVie(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    int cible = 0;
    int delta = 0;
    if (!lireEntier(req, "joueur", joueur) || !lireEntier(req, "cible", cible) ||
        !lireEntier(req, "delta", delta)) {
        callback(erreur(drogon::k400BadRequest,
                        "Corps attendu : {\"joueur\": <entier>, \"cible\": <entier>, \"delta\": <entier>}"));
        return;
    }
    callback(appliquer(joueur, magic::Action::changerVie(cible, delta)));
}

void JeuController::finDuTour(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    if (!lireEntier(req, "joueur", joueur)) {
        callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"joueur\": <entier>}"));
        return;
    }
    callback(appliquer(joueur, magic::Action::finDuTour()));
}

void JeuController::passerPriorite(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    if (!lireEntier(req, "joueur", joueur)) {
        callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"joueur\": <entier>}"));
        return;
    }
    callback(appliquer(joueur, magic::Action::passerPriorite()));
}

// liens : [{"de": <objet>, "joueur": <booléen>, "vers": <entier>}] ; false si le format est mauvais
static bool lireLiens(const drogon::HttpRequestPtr& req, std::vector<magic::Lien>& liens) {
    const std::shared_ptr<Json::Value> corps = req->getJsonObject();
    if (!corps || !corps->isObject() || !(*corps)["liens"].isArray()) return false;
    for (const Json::Value& json : (*corps)["liens"]) {
        if (!json.isObject() || !json["de"].isInt() || !json["vers"].isInt()) return false;
        magic::Lien lien;
        lien.de = json["de"].asInt();
        lien.vers = json["joueur"].asBool() ? magic::Cible::deJoueur(json["vers"].asInt()) : magic::Cible::deObjet(json["vers"].asInt());
        liens.push_back(lien);
    }
    return true;
}

void JeuController::resoudre(
    const drogon::HttpRequestPtr&,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    try {
        ReponseAction reponse;
        if (!service_.resoudre(reponse)) {
            callback(erreur(drogon::k404NotFound, "Aucune partie en cours."));
            return;
        }
        callback(drogon::HttpResponse::newHttpJsonResponse(reponse.json));
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::avancer(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    try {
        std::string etape;
        if (!lireTexte(req, "jusqua", etape)) {
            callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"jusqua\": \"entretien|pioche|principale1|debut_combat|attaquants|bloqueurs|degats|fin_combat|principale2|fin\"}"));
            return;
        }
        ReponseAction reponse;
        if (!service_.avancer(etape, reponse)) {
            callback(erreur(drogon::k404NotFound, "Aucune partie en cours, ou étape inconnue."));
            return;
        }
        callback(drogon::HttpResponse::newHttpJsonResponse(reponse.json));
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::mulligan(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    if (!lireEntier(req, "joueur", joueur)) {
        callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"joueur\": <entier>}"));
        return;
    }
    callback(appliquer(joueur, magic::Action::mulligan()));
}

void JeuController::garderMain(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    if (!lireEntier(req, "joueur", joueur)) {
        callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"joueur\": <entier>}"));
        return;
    }
    callback(appliquer(joueur, magic::Action::garderMain()));
}

void JeuController::sauvegarde(
    const drogon::HttpRequestPtr&,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    try {
        Json::Value json;
        if (!service_.sauvegarde(json)) {
            callback(erreur(drogon::k404NotFound, "Aucune partie en cours."));
            return;
        }
        callback(drogon::HttpResponse::newHttpJsonResponse(json));
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::reprendre(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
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
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::abandonner(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    if (!lireEntier(req, "joueur", joueur)) {
        callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"joueur\": <entier>}"));
        return;
    }
    callback(appliquer(joueur, magic::Action::abandonner()));
}

void JeuController::declarerAttaquants(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    std::vector<magic::Lien> liens;
    if (!lireEntier(req, "joueur", joueur) || !lireLiens(req, liens)) {
        callback(erreur(drogon::k400BadRequest,
                        "Corps attendu : {\"joueur\": <entier>, \"liens\": [{\"de\": <attaquant>, \"joueur\": <booléen>, \"vers\": <joueur ou planeswalker>}]}"));
        return;
    }
    callback(appliquer(joueur, magic::Action::declarerAttaquants(liens)));
}

void JeuController::declarerBloqueurs(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    std::vector<magic::Lien> liens;
    if (!lireEntier(req, "joueur", joueur) || !lireLiens(req, liens)) {
        callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"joueur\": <entier>, \"liens\": [{\"de\": <bloqueur>, \"vers\": <attaquant>}]}"));
        return;
    }
    callback(appliquer(joueur, magic::Action::declarerBloqueurs(liens)));
}

void JeuController::repartirDegats(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    int objet = 0;
    const std::shared_ptr<Json::Value> corps = req->getJsonObject();
    if (!lireEntier(req, "joueur", joueur) || !lireEntier(req, "objet", objet) || !(*corps)["quantites"].isArray()) {
        callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"joueur\": <entier>, \"objet\": <attaquant>, \"quantites\": [<entier>, ...]}"));
        return;
    }
    std::vector<int> quantites;
    for (const Json::Value& valeur : (*corps)["quantites"]) quantites.push_back(valeur.asInt());
    callback(appliquer(joueur, magic::Action::repartirDegats(objet, quantites)));
}

void JeuController::piloter(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    int vehicule = 0;
    const std::shared_ptr<Json::Value> corps = req->getJsonObject();
    if (!lireEntier(req, "joueur", joueur) || !lireEntier(req, "objet", vehicule) || !(*corps)["equipage"].isArray()) {
        callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"joueur\": <entier>, \"objet\": <véhicule>, \"equipage\": [<créature>, ...]}"));
        return;
    }
    std::vector<int> equipage;
    for (const Json::Value& creature : (*corps)["equipage"]) equipage.push_back(creature.asInt());
    callback(appliquer(joueur, magic::Action::piloter(vehicule, equipage)));
}

void JeuController::activerCapacite(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    int objet = 0;
    int capacite = 0;
    if (!lireEntier(req, "joueur", joueur) || !lireEntier(req, "objet", objet) || !lireEntier(req, "capacite", capacite)) {
        callback(erreur(drogon::k400BadRequest,
                        "Corps attendu : {\"joueur\": <entier>, \"objet\": <entier>, \"capacite\": <entier>, \"x\": <entier> (facultatif), "
                        "\"cibles\": [{\"joueur\": <booléen>, \"id\": <entier>}] (facultatif)}"));
        return;
    }
    magic::Action action = magic::Action::activerCapacite(objet, capacite);
    lireEntier(req, "x", action.x);
    const std::shared_ptr<Json::Value> corps = req->getJsonObject();
    for (const Json::Value& cible : (*corps)["cibles"]) {
        if (!cible.isObject() || !cible["id"].isInt()) {
            callback(erreur(drogon::k400BadRequest, "Chaque cible : {\"joueur\": <booléen>, \"id\": <entier>}"));
            return;
        }
        action.cibles.push_back(cible["joueur"].asBool() ? magic::Cible::deJoueur(cible["id"].asInt()) : magic::Cible::deObjet(cible["id"].asInt()));
    }
    callback(appliquer(joueur, action));
}

void JeuController::cibles(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    try {
        int joueur = 0;
        int objet = 0;
        int mode = 0;
        if (!lireEntierRequete(req, "joueur", joueur) || !lireEntierRequete(req, "objet", objet)) {
            callback(erreur(drogon::k400BadRequest, "Paramètres attendus : ?joueur=<entier>&objet=<entier>[&mode=<entier>]"));
            return;
        }
        lireEntierRequete(req, "mode", mode);
        int capacite = -1;
        lireEntierRequete(req, "capacite", capacite);
        Json::Value json;
        if (!service_.cibles(joueur, objet, mode, capacite, json)) {
            callback(erreur(drogon::k404NotFound, "Aucune partie en cours."));
            return;
        }
        callback(drogon::HttpResponse::newHttpJsonResponse(json));
    } catch (const std::exception& e) {
        callback(erreurInterne(e));
    }
}

void JeuController::choisir(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    const std::shared_ptr<Json::Value> corps = req->getJsonObject();
    if (!lireEntier(req, "joueur", joueur) || !(*corps)["choix"].isArray()) {
        callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"joueur\": <entier>, \"choix\": [<entier>, ...]}"));
        return;
    }
    std::vector<int> choix;
    for (const Json::Value& valeur : (*corps)["choix"]) {
        if (!valeur.isInt()) {
            callback(erreur(drogon::k400BadRequest, "\"choix\" ne contient que des entiers."));
            return;
        }
        choix.push_back(valeur.asInt());
    }
    callback(appliquer(joueur, magic::Action::choisir(choix)));
}

void JeuController::lancerSort(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    int objet = 0;
    if (!lireEntier(req, "joueur", joueur) || !lireEntier(req, "objet", objet)) {
        callback(erreur(drogon::k400BadRequest,
                        "Corps attendu : {\"joueur\": <entier>, \"objet\": <entier>, \"x\": <entier> (facultatif), "
                        "\"paiement\": {\"R\": <entier>, ...} (facultatif)}"));
        return;
    }
    magic::Action action = magic::Action::lancerSort(objet);
    lireEntier(req, "x", action.x);
    lireEntier(req, "mode", action.mode);

    const std::shared_ptr<Json::Value> corps = req->getJsonObject();
    for (const Json::Value& cible : (*corps)["cibles"]) {
        if (!cible.isObject() || !cible["id"].isInt()) {
            callback(erreur(drogon::k400BadRequest, "Chaque cible : {\"joueur\": <booléen>, \"id\": <entier>}"));
            return;
        }
        action.cibles.push_back(cible["joueur"].asBool() ? magic::Cible::deJoueur(cible["id"].asInt()) : magic::Cible::deObjet(cible["id"].asInt()));
    }

    const Json::Value& paiement = (*corps)["paiement"];
    if (paiement.isObject()) {
        action.paiement = std::vector<int>(magic::kNbMana, 0);
        for (int i = 0; i < magic::kNbMana; ++i) {
            const Json::Value& quantite = paiement[magic::symboleMana(static_cast<magic::Mana>(i))];
            if (quantite.isInt()) action.paiement[i] = quantite.asInt();
        }
    }
    callback(appliquer(joueur, action));
}

void JeuController::empiler(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    int objet = 0;
    if (!lireEntier(req, "joueur", joueur) || !lireEntier(req, "objet", objet)) {
        callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"joueur\": <entier>, \"objet\": <entier>}"));
        return;
    }
    callback(appliquer(joueur, magic::Action::empiler(objet)));
}

void JeuController::jouerTerrain(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    int joueur = 0;
    int objet = 0;
    if (!lireEntier(req, "joueur", joueur) || !lireEntier(req, "objet", objet)) {
        callback(erreur(drogon::k400BadRequest, "Corps attendu : {\"joueur\": <entier>, \"objet\": <entier>}"));
        return;
    }
    callback(appliquer(joueur, magic::Action::jouerTerrain(objet)));
}

drogon::HttpResponsePtr JeuController::appliquer(magic::JoueurId joueur, const magic::Action& action) {
    try {
        ReponseAction reponse;
        if (!service_.appliquer(joueur, action, reponse)) {
            return erreur(drogon::k404NotFound, "Aucune partie en cours.");
        }
        auto http = drogon::HttpResponse::newHttpJsonResponse(reponse.json);
        if (!reponse.accepte) http->setStatusCode(drogon::k409Conflict);
        return http;
    } catch (const std::exception& e) {
        return erreurInterne(e);
    }
}
