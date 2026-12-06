#include "magic/io/SauvegardeJson.hpp"

namespace magic {

static Json::Value entiers(const std::vector<int>& valeurs) {
    Json::Value json(Json::arrayValue);
    for (int valeur : valeurs) json.append(valeur);
    return json;
}

static Json::Value cibleVersJson(const Cible& cible) {
    Json::Value json;
    json["joueur"] = cible.joueur;
    json["id"] = cible.id;
    return json;
}

static Json::Value actionVersJson(const Action& action) {
    Json::Value json;
    json["type"] = static_cast<int>(action.type);
    json["objet"] = action.objet;
    json["zone"] = static_cast<int>(action.zone);
    json["cible"] = action.cible;
    json["delta"] = action.delta;
    json["mana"] = static_cast<int>(action.mana);
    json["x"] = action.x;
    json["mode"] = action.mode;
    json["capacite"] = action.capacite;
    json["paiement"] = entiers(action.paiement);
    json["choix"] = entiers(action.choix);
    json["cibles"] = Json::arrayValue;
    for (const Cible& cible : action.cibles) json["cibles"].append(cibleVersJson(cible));
    json["liens"] = Json::arrayValue;
    for (const Lien& lien : action.liens) {
        Json::Value l = cibleVersJson(lien.vers);
        l["de"] = lien.de;
        json["liens"].append(l);
    }
    return json;
}

Json::Value sauvegardeVersJson(const Sauvegarde& sauvegarde) {
    Json::Value json;
    json["graine"] = sauvegarde.graine;
    json["modeBac"] = sauvegarde.options.modeBac;
    json["mulligan"] = sauvegarde.options.mulligan;
    json["mainInitiale"] = sauvegarde.options.mainInitiale;
    json["premierJoueur"] = sauvegarde.options.premierJoueur;
    json["actions"] = Json::arrayValue;
    for (const ActionJouee& jouee : sauvegarde.actions) {
        Json::Value a;
        a["joueur"] = jouee.joueur;
        a["action"] = actionVersJson(jouee.action);
        json["actions"].append(a);
    }
    return json;
}

static std::vector<int> lireEntiers(const Json::Value& json) {
    std::vector<int> valeurs;
    for (const Json::Value& valeur : json) valeurs.push_back(valeur.asInt());
    return valeurs;
}

static Cible lireCible(const Json::Value& json) {
    return json["joueur"].asBool() ? Cible::deJoueur(json["id"].asInt()) : Cible::deObjet(json["id"].asInt());
}

static bool lireAction(const Json::Value& json, Action& action) {
    if (!json.isObject() || !json["type"].isInt()) return false;
    action.type = static_cast<TypeAction>(json["type"].asInt());
    action.objet = json["objet"].asInt();
    action.zone = static_cast<Zone>(json["zone"].asInt());
    action.cible = json["cible"].asInt();
    action.delta = json["delta"].asInt();
    action.mana = static_cast<Mana>(json["mana"].asInt());
    action.x = json["x"].asInt();
    action.mode = json["mode"].asInt();
    action.capacite = json["capacite"].asInt();
    action.paiement = lireEntiers(json["paiement"]);
    action.choix = lireEntiers(json["choix"]);
    for (const Json::Value& cible : json["cibles"]) action.cibles.push_back(lireCible(cible));
    for (const Json::Value& l : json["liens"]) {
        Lien lien;
        lien.de = l["de"].asInt();
        lien.vers = lireCible(l);
        action.liens.push_back(lien);
    }
    return true;
}

bool sauvegardeDepuisJson(const Json::Value& json, Sauvegarde& sauvegarde, std::string& erreur) {
    if (!json.isObject() || !json["graine"].isUInt() || !json["actions"].isArray() || !json["mulligan"].isBool() || !json["premierJoueur"].isInt()) {
        erreur = "Sauvegarde invalide : il faut graine, mulligan, premierJoueur et actions.";
        return false;
    }
    sauvegarde.graine = json["graine"].asUInt();
    sauvegarde.options.modeBac = json["modeBac"].asBool();
    sauvegarde.options.mulligan = json["mulligan"].asBool();
    sauvegarde.options.mainInitiale = json["mainInitiale"].isInt() ? json["mainInitiale"].asInt() : 7;
    sauvegarde.options.premierJoueur = json["premierJoueur"].asInt();
    sauvegarde.actions.clear();
    for (const Json::Value& a : json["actions"]) {
        ActionJouee jouee;
        jouee.joueur = a["joueur"].asInt();
        if (!lireAction(a["action"], jouee.action)) {
            erreur = "Sauvegarde invalide : une action est mal formée.";
            return false;
        }
        sauvegarde.actions.push_back(jouee);
    }
    return true;
}

}
