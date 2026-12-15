#include "JeuService.h"

#include <ctime>

#include "Coups.h"
#include "PartieJson.h"
#include "cartes/Chargement.hpp"
#include "cartes/Jetons.hpp"
#include "textes/Explication.hpp"
#include "textes/NomsDesCodes.hpp"
#include "textes/TextesDesFaits.hpp"
#include "textes/TextesDesRefus.hpp"

static const char* const kJoueurs[] = {"Alice", "Bob"};
static const char* const kDecksParDefaut[] = {"deck_1", "deck_2"};
static const int kNombreDeJoueurs = 2;

JeuService::JeuService() = default;

std::vector<Deck> JeuService::chargerLesDecks(const std::vector<std::vector<LigneDeDeck>>& listes) const {
    std::vector<Deck> decks;
    for (int joueur = 0; joueur < kNombreDeJoueurs; ++joueur) {
        decks.push_back(Deck{kJoueurs[joueur], lireCartes(decks_.base(), listes[joueur])});
    }
    return decks;
}

static Json::Value listesJson(const std::vector<std::vector<LigneDeDeck>>& listes) {
    Json::Value json(Json::arrayValue);
    for (const std::vector<LigneDeDeck>& liste : listes) {
        Json::Value deck;
        deck["cartes"] = Json::Value(Json::arrayValue);
        for (const LigneDeDeck& ligne : liste) {
            Json::Value carte;
            carte["id"] = ligne.id;
            carte["quantite"] = ligne.quantite;
            deck["cartes"].append(carte);
        }
        json.append(deck);
    }
    return json;
}

Json::Value JeuService::creer(unsigned graine, const std::vector<std::string>& ids) {
    std::vector<std::vector<LigneDeDeck>> listes;
    for (int joueur = 0; joueur < kNombreDeJoueurs; ++joueur) {
        const bool donne = joueur < static_cast<int>(ids.size()) && !ids[joueur].empty();
        listes.push_back(decks_.lignes(donne ? ids[joueur] : kDecksParDefaut[joueur]));
    }
    std::lock_guard<std::mutex> verrou(mutex_);
    graine_ = graine == 0 ? static_cast<unsigned>(std::time(nullptr)) : graine;
    partie_ = std::make_unique<Partie>(chargerLesDecks(listes), graine_, lireJetons(decks_.base()));
    listes_ = listes;
    requetes_ = Json::Value(Json::arrayValue);
    return partieJson(*partie_, graine_);
}

bool JeuService::agir(const std::string& route, const Json::Value& corps, ReponseAction& reponse, std::string& erreur) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!partie_) return false;

    const int debut = partie_->journal().evenements.size();
    const Resultat resultat = jouerRequete(*partie_, route, corps, erreur);
    if (!erreur.empty()) return true;

    if (resultat.accepte || resultat.refus != refus_pas_encore_gere) {
        Json::Value requete;
        requete["route"] = route;
        requete["corps"] = corps;
        requetes_.append(requete);
    }

    reponse.accepte = resultat.accepte;
    reponse.json = Json::Value();
    reponse.json["accepte"] = resultat.accepte;
    reponse.json["partieTerminee"] = partie_->etat().partieTerminee;
    reponse.json["vainqueur"] = partie_->etat().vainqueur;
    reponse.json["evenements"] = evenementsJson(*partie_, debut);
    if (!resultat.accepte) {
        reponse.json["refus"] = phraseDuRefus(resultat.refus, resultat.valeurDuRefus);
        reponse.json["regle"] = cleDuRefus(resultat.refus);
        Json::Value parametres(Json::objectValue);
        parametres["valeur"] = resultat.valeurDuRefus;
        reponse.json["parametres"] = parametres;
    }
    if (resultat.accepte || partie_->journal().evenements.size() > debut + 1) {
        reponse.json["partie"] = partieJson(*partie_, graine_);
    }
    return true;
}

bool JeuService::sauvegarde(Json::Value& resultat) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!partie_) return false;
    resultat = Json::Value();
    resultat["graine"] = graine_;
    resultat["decks"] = listesJson(listes_);
    resultat["requetes"] = requetes_;
    return true;
}

bool JeuService::reprendre(const Json::Value& sauvegarde, Json::Value& resultat, std::string& erreur) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!sauvegarde.isObject() || !sauvegarde["graine"].isUInt() || sauvegarde["graine"].asUInt() == 0 || !sauvegarde["requetes"].isArray()) {
        erreur = "Sauvegarde attendue : {\"graine\": <entier>, \"requetes\": [{\"route\": <texte>, \"corps\": {...}}]}";
        return false;
    }
    const unsigned graine = sauvegarde["graine"].asUInt();
    // sans "decks" (sauvegarde d'avant le choix des decks) : decks par défaut
    std::vector<std::vector<LigneDeDeck>> listes;
    const Json::Value& decks = sauvegarde["decks"];
    if (decks.isNull()) {
        for (int joueur = 0; joueur < kNombreDeJoueurs; ++joueur) listes.push_back(decks_.lignes(kDecksParDefaut[joueur]));
    } else if (!decks.isArray() || static_cast<int>(decks.size()) != kNombreDeJoueurs) {
        erreur = "\"decks\" attendu : un deck par joueur, [{\"cartes\": [{\"id\": <texte>, \"quantite\": N}, ...]}, ...]";
        return false;
    } else {
        for (const Json::Value& deck : decks) {
            if (!deck.isObject() || !deck["cartes"].isArray() || deck["cartes"].empty()) {
                erreur = "Chaque deck de la sauvegarde : {\"cartes\": [{\"id\": <texte>, \"quantite\": N}, ...]}";
                return false;
            }
            std::vector<LigneDeDeck> liste;
            try {
                for (const Json::Value& carte : deck["cartes"]) liste.push_back(lireLigne(carte, "de la sauvegarde"));
            } catch (const std::runtime_error& e) {
                erreur = e.what();
                return false;
            }
            listes.push_back(liste);
        }
    }
    std::unique_ptr<Partie> partie;
    try {
        partie = std::make_unique<Partie>(chargerLesDecks(listes), graine, lireJetons(decks_.base()));
    } catch (const std::runtime_error& e) {
        erreur = e.what();
        return false;
    }
    for (const Json::Value& requete : sauvegarde["requetes"]) {
        if (!requete.isObject() || !requete["route"].isString()) {
            erreur = "Chaque requête : {\"route\": <texte>, \"corps\": {...}}";
            return false;
        }
        jouerRequete(*partie, requete["route"].asString(), requete["corps"], erreur);
        if (!erreur.empty()) {
            erreur = "Requête « " + requete["route"].asString() + " » invalide : " + erreur;
            return false;
        }
    }
    partie_ = std::move(partie);
    listes_ = listes;
    graine_ = graine;
    requetes_ = sauvegarde["requetes"];
    resultat = partieJson(*partie_, graine_);
    return true;
}

bool JeuService::etat(Json::Value& resultat) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!partie_) return false;
    resultat = partieJson(*partie_, graine_);
    return true;
}

bool JeuService::journal(Json::Value& resultat) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!partie_) return false;
    resultat = evenementsJson(*partie_, 0);
    return true;
}

bool JeuService::explication(int id, Json::Value& resultat) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!partie_) return false;
    resultat = Json::Value(Json::arrayValue);
    for (int cause : chaineDesCauses(partie_->journal(), id)) resultat.append(evenementJson(*partie_, cause));
    return true;
}

bool JeuService::traces(int id, Json::Value& resultat) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!partie_) return false;
    resultat = Json::Value(Json::arrayValue);
    for (const LigneDeTrace& ligne : partie_->tracesAvant(id)) {
        Json::Value json;
        json["genre"] = cleDuGenreDeTrace(ligne.genre);
        json["regle"] = ligne.regle;
        json["faits"] = faitsLisibles(partie_->etat(), ligne.faits);
        resultat.append(json);
    }
    return true;
}

bool JeuService::cibles(int joueur, int objet, int mode, int capacite, Json::Value& resultat) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!partie_) return false;
    resultat = Json::Value(Json::arrayValue);
    for (const std::vector<Cible>& possibles : partie_->ciblesPossibles(joueur, objet, mode, capacite)) {
        Json::Value liste(Json::arrayValue);
        for (const Cible& cible : possibles) {
            Json::Value json;
            json["joueur"] = cible.joueur;
            json["id"] = cible.id;
            json["nom"] = cible.joueur ? partie_->etat().joueurs[cible.id].nom : partie_->etat().objets[cible.id].carte->nomAffiche;
            liste.append(json);
        }
        resultat.append(liste);
    }
    return true;
}
