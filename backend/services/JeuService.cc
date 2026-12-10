#include "JeuService.h"
#include <cstdlib>
#include <ctime>
#include <iostream>

#include "magic/Capacite.hpp"
#include "magic/Explicateur.hpp"
#include "magic/Jetons.hpp"
#include "magic/io/SauvegardeJson.hpp"
#include <vector>

struct Participant {
    const char* nom;
    const char* deck;
};

static const Participant kParticipants[] = {{"Alice", "deck_1"}, {"Bob", "deck_2"}};

struct ZoneNommee {
    magic::Zone zone;
    const char* cle;
};

static const ZoneNommee kZones[] = {
    {magic::Zone::Bibliotheque, "bibliotheque"},
    {magic::Zone::Main, "main"},
    {magic::Zone::ChampDeBataille, "champ_de_bataille"},
    {magic::Zone::Cimetiere, "cimetiere"},
    {magic::Zone::Exil, "exil"},
};

static const char* clePhase(magic::Phase phase) {
    switch (phase) {
        case magic::Phase::Debut: return "debut";
        case magic::Phase::Principale1: return "principale1";
        case magic::Phase::Combat: return "combat";
        case magic::Phase::Principale2: return "principale2";
        case magic::Phase::Fin: return "fin";
    }
    return "inconnue";
}

static const char* cleEtape(magic::Etape etape) {
    switch (etape) {
        case magic::Etape::Degagement: return "degagement";
        case magic::Etape::Entretien: return "entretien";
        case magic::Etape::Pioche: return "pioche";
        case magic::Etape::Principale1: return "principale1";
        case magic::Etape::DebutCombat: return "debut_combat";
        case magic::Etape::Attaquants: return "attaquants";
        case magic::Etape::Bloqueurs: return "bloqueurs";
        case magic::Etape::DegatsInitiative: return "degats_initiative";
        case magic::Etape::Degats: return "degats";
        case magic::Etape::FinCombat: return "fin_combat";
        case magic::Etape::Principale2: return "principale2";
        case magic::Etape::Fin: return "fin";
        case magic::Etape::Nettoyage: return "nettoyage";
    }
    return "inconnue";
}

static std::string env(const char* nom, const char* defaut) {
    const char* valeur = std::getenv(nom);
    return valeur ? valeur : defaut;
}

static Json::Value carteJson(const magic::Etat& etat, magic::ObjetId id) {
    const magic::Objet& objet = etat.objets[id];
    Json::Value json;
    json["id"] = id;
    json["nom"] = objet.carte->nomAffiche();
    json["image"] = objet.carte->image;
    json["mana"] = objet.carte->coutMana;
    json["description"] = objet.carte->texteAffiche();
    json["engage"] = objet.engage;
    json["ligneType"] = objet.carte->ligneType;
    json["typeAffiche"] = objet.carte->typeAffiche();
    json["estTerrain"] = objet.carte->estTerrain();
    json["estCreature"] = objet.carte->estCreature();
    json["degats"] = objet.degats;
    json["jeton"] = objet.jeton;
    json["attacheA"] = objet.attacheA;
    json["controleur"] = objet.controleur;
    Json::Value compteurs(Json::objectValue);
    for (const auto& compteur : objet.compteurs) compteurs[compteur.first] = compteur.second;
    json["compteurs"] = compteurs;
    json["manaManquant"] = magic::manaManquant(etat, objet.controleur, id);  // pour lancer la carte, avec X = 0
    json["energieManquante"] = magic::energieManquante(etat, objet.controleur, id);
    json["xMaximum"] = magic::xMaximum(etat, objet.controleur, id);
    json["capacites"] = Json::arrayValue;
    for (const magic::Capacite& capacite : magic::lireCapacites(*objet.carte)) {
        Json::Value c;
        c["indice"] = capacite.indice;
        c["genre"] = capacite.genre == magic::GenreCapacite::Activee ? "activee" : (capacite.genre == magic::GenreCapacite::Mana ? "mana" : (capacite.genre == magic::GenreCapacite::Loyaute ? "loyaute" : "declenchee"));
        c["texte"] = capacite.texte;
        c["texteAffiche"] = magic::texteAffiche(*objet.carte, capacite);
        c["supportee"] = capacite.supportee;
        c["raison"] = capacite.raison;
        c["manaManquant"] = magic::manaManquant(etat, objet.controleur, id, capacite.indice);
        c["energieManquante"] = magic::energieManquante(etat, objet.controleur, id, capacite.indice);
        json["capacites"].append(c);
    }
    json["force"] = objet.carte->force;
    json["endurance"] = objet.carte->endurance;
    return json;
}

static Json::Value evenementJson(const magic::Evenement& evenement) {
    Json::Value json;
    json["id"] = evenement.id;
    json["cause"] = evenement.cause;
    json["source"] = evenement.source;
    json["type"] = evenement.type;
    json["regle"] = evenement.regle;
    json["cr"] = evenement.cr;
    json["texte"] = evenement.texte;
    Json::Value parametres(Json::objectValue);
    for (const auto& parametre : evenement.parametres) parametres[parametre.first] = parametre.second;
    json["parametres"] = parametres;
    return json;
}

static Json::Value cibleJson(const magic::Etat& etat, const magic::Cible& cible) {
    Json::Value json;
    json["joueur"] = cible.joueur;
    json["id"] = cible.id;
    json["nom"] = cible.joueur ? etat.joueurs[cible.id].nom : etat.objets[cible.id].carte->nomAffiche();
    return json;
}

static Json::Value partieJson(const magic::Game& jeu) {
    const magic::Etat& etat = jeu.etat();
    Json::Value json;
    json["graine"] = jeu.graine();
    json["tour"] = etat.tour;
    json["joueurActif"] = etat.joueurActif;
    json["joueurAttendu"] = etat.joueurAttendu;
    json["phase"] = clePhase(etat.phase());
    json["etape"] = etat.miseEnPlace.active ? "mise_en_place" : cleEtape(etat.etape);
    json["miseEnPlace"] = Json::nullValue;
    if (etat.miseEnPlace.active) {
        Json::Value mise;
        mise["decideur"] = etat.miseEnPlace.decideur;
        mise["mulligans"] = Json::arrayValue;
        for (int n : etat.miseEnPlace.mulligans) mise["mulligans"].append(n);
        json["miseEnPlace"] = mise;
    }
    json["modeBac"] = etat.modeBac;
    json["partieTerminee"] = etat.partieTerminee;
    json["vainqueur"] = etat.vainqueur;
    json["joueurAvecPriorite"] = etat.joueurAvecPriorite;
    json["passesConsecutives"] = etat.passesConsecutives;
    json["declaration"] = etat.declaration == magic::Declaration::Aucune ? "aucune" : (etat.declaration == magic::Declaration::Attaquants ? "attaquants" : "bloqueurs");
    json["combat"] = Json::arrayValue;
    for (const magic::Attaque& attaque : etat.combat.attaques) {
        Json::Value a;
        a["attaquant"] = attaque.attaquant;
        a["cible"] = cibleJson(etat, attaque.cible);
        a["bloqueurs"] = Json::arrayValue;
        for (magic::ObjetId bloqueur : attaque.bloqueurs) a["bloqueurs"].append(bloqueur);
        json["combat"].append(a);
    }
    json["choixEnAttente"] = Json::nullValue;
    if (etat.choix.actif) {
        Json::Value choix;
        choix["joueur"] = etat.choix.joueur;
        choix["min"] = etat.choix.min;
        choix["max"] = etat.choix.max;
        choix["source"] = etat.choix.source;
        choix["genre"] = etat.choix.genre == magic::GenreChoix::Defausse ? "defausse" : etat.choix.genre == magic::GenreChoix::Surveillance ? "surveillance" :
                         etat.choix.genre == magic::GenreChoix::OuiNon ? "oui_non" : etat.choix.genre == magic::GenreChoix::Mode ? "mode" :
                         etat.choix.genre == magic::GenreChoix::Ordre ? "ordre" : etat.choix.genre == magic::GenreChoix::Legende ? "legende" : "fond";
        choix["options"] = Json::arrayValue;
        choix["cartes"] = Json::arrayValue;
        const bool descriptionsDeCartes = etat.choix.genre != magic::GenreChoix::OuiNon && etat.choix.genre != magic::GenreChoix::Mode && etat.choix.genre != magic::GenreChoix::Ordre;
        for (int option : etat.choix.options) {
            choix["options"].append(option);
            if (descriptionsDeCartes) choix["cartes"].append(carteJson(etat, option));
        }
        json["choixEnAttente"] = choix;
    }
    json["declencheursEnAttente"] = Json::arrayValue;
    for (const magic::Declencheur& declencheur : etat.declencheursEnAttente) {
        Json::Value d;
        d["source"] = carteJson(etat, declencheur.source);
        d["controleur"] = declencheur.controleur;
        const magic::Carte& carteSource = *etat.objets[declencheur.source].carte;
        d["texte"] = magic::texteAffiche(carteSource, magic::lireCapacites(carteSource)[declencheur.capacite]);
        json["declencheursEnAttente"].append(d);
    }
    json["pile"] = Json::arrayValue;
    for (const magic::ElementPile& element : etat.pile) {
        Json::Value e;
        e["genre"] = element.genre == magic::GenreElement::Sort ? "sort" : (element.genre == magic::GenreElement::CapaciteActivee ? "capacite_activee" : "capacite_declenchee");
        e["controleur"] = element.controleur;
        e["source"] = carteJson(etat, element.source);
        e["x"] = element.x;
        e["capacite"] = element.capacite;
        e["cibles"] = Json::arrayValue;
        for (const magic::Cible& cible : element.cibles) e["cibles"].append(cibleJson(etat, cible));
        json["pile"].append(e);
    }
    json["joueurs"] = Json::arrayValue;
    for (const magic::Joueur& joueur : etat.joueurs) {
        Json::Value j;
        j["nom"] = joueur.nom;
        j["vie"] = joueur.vie;
        j["terrainsJoues"] = joueur.terrainsJoues;
        j["energie"] = joueur.energie;
        j["perdu"] = joueur.statut == magic::StatutJoueur::Perdu;
        Json::Value reserve(Json::objectValue);
        for (int i = 0; i < magic::kNbMana; ++i) reserve[magic::symboleMana(static_cast<magic::Mana>(i))] = joueur.reserve[i];
        j["reserve"] = reserve;
        j["bibliotheque"] = static_cast<int>(joueur.zone(magic::Zone::Bibliotheque).size());
        for (const ZoneNommee& nommee : kZones) {
            if (nommee.zone == magic::Zone::Bibliotheque) continue;
            Json::Value cartes(Json::arrayValue);
            for (magic::ObjetId id : joueur.zone(nommee.zone)) cartes.append(carteJson(etat, id));
            j[nommee.cle] = cartes;
        }
        json["joueurs"].append(j);
    }
    return json;
}

bool zoneDepuisCle(const std::string& cle, magic::Zone& zone) {
    for (const ZoneNommee& nommee : kZones) {
        if (cle == nommee.cle) {
            zone = nommee.zone;
            return true;
        }
    }
    return false;
}

JeuService::JeuService()
    : decks_(env("DECKS_DIR", "../resources"), env("CARTES_DB", "../data/database.sqlite")) {
    try {
        magic::Jetons::enregistrer(decks_.jetons());
    } catch (const std::exception& e) {
        // les jetons seront créés sans image
        std::cerr << "Jetons non chargés : " << e.what() << '\n';
    }
}

std::vector<magic::Deck> JeuService::chargerLesDecks() {
    std::vector<magic::Deck> decks;
    for (const Participant& participant : kParticipants) {
        decks.push_back(decks_.charger(participant.deck, participant.nom));
    }
    return decks;
}

Json::Value JeuService::creer(bool bac, bool rapide, unsigned graine) {
    std::lock_guard<std::mutex> verrou(mutex_);

    auto jeu = std::make_unique<magic::Game>(chargerLesDecks());
    magic::Options options = rapide ? magic::Options() : magic::Options::reglesCompletes();
    options.modeBac = bac;
    jeu->lancer(graine == 0 ? static_cast<unsigned>(std::time(nullptr)) : graine, options);
    jeu_ = std::move(jeu);
    return partieJson(*jeu_);
}

void JeuService::remplir(const magic::Resultat& resultat, ReponseAction& reponse) {
    reponse.accepte = resultat.accepte;
    reponse.json = Json::Value();
    reponse.json["accepte"] = resultat.accepte;
    reponse.json["refus"] = resultat.refus;
    reponse.json["regle"] = resultat.regle;
    reponse.json["partieTerminee"] = resultat.partieTerminee;
    reponse.json["vainqueur"] = resultat.vainqueur;
    Json::Value evenements(Json::arrayValue);
    for (const magic::Evenement& evenement : resultat.evenements) evenements.append(evenementJson(evenement));
    reponse.json["evenements"] = evenements;
    reponse.json["partie"] = partieJson(*jeu_);
}

bool JeuService::avancer(const std::string& cle, ReponseAction& reponse) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!jeu_) return false;

    magic::Etape etape = magic::Etape::Entretien;
    bool connue = false;
    for (int i = 0; i <= static_cast<int>(magic::Etape::Nettoyage); ++i) {
        if (cle == cleEtape(static_cast<magic::Etape>(i))) {
            etape = static_cast<magic::Etape>(i);
            connue = true;
        }
    }
    if (!connue) return false;

    remplir(jeu_->avancerJusqua(etape), reponse);
    return true;
}

bool JeuService::resoudre(ReponseAction& reponse) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!jeu_) return false;
    remplir(jeu_->resoudrePile(), reponse);
    return true;
}

bool JeuService::sauvegarde(Json::Value& resultat) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!jeu_) return false;
    resultat = magic::sauvegardeVersJson(jeu_->sauvegarde());
    return true;
}

bool JeuService::reprendre(const Json::Value& sauvegarde, Json::Value& resultat, std::string& erreur) {
    std::lock_guard<std::mutex> verrou(mutex_);

    magic::Sauvegarde lue;
    if (!magic::sauvegardeDepuisJson(sauvegarde, lue, erreur)) return false;
    auto jeu = std::make_unique<magic::Game>(chargerLesDecks());
    jeu->reprendre(lue);
    jeu_ = std::move(jeu);
    resultat = partieJson(*jeu_);
    return true;
}

bool JeuService::etat(Json::Value& resultat) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!jeu_) return false;
    resultat = partieJson(*jeu_);
    return true;
}

bool JeuService::cibles(magic::JoueurId joueur, magic::ObjetId objet, int mode, int capacite, Json::Value& resultat) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!jeu_) return false;
    resultat = Json::Value(Json::arrayValue);
    for (const std::vector<magic::Cible>& parCible : jeu_->ciblesPossibles(joueur, objet, mode, capacite)) {
        Json::Value liste(Json::arrayValue);
        for (const magic::Cible& cible : parCible) liste.append(cibleJson(jeu_->etat(), cible));
        resultat.append(liste);
    }
    return true;
}

bool JeuService::journal(Json::Value& resultat) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!jeu_) return false;
    resultat = Json::Value(Json::arrayValue);
    for (const magic::Evenement& evenement : jeu_->journal()) resultat.append(evenementJson(evenement));
    return true;
}

bool JeuService::explication(int id, Json::Value& resultat) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!jeu_) return false;
    resultat = Json::Value(Json::arrayValue);
    const std::vector<magic::Evenement>& evenements = jeu_->journal();
    for (int cause : magic::Explicateur::chaine(evenements, id)) resultat.append(evenementJson(evenements[cause]));
    return true;
}

bool JeuService::appliquer(magic::JoueurId joueur, const magic::Action& action, ReponseAction& reponse) {
    std::lock_guard<std::mutex> verrou(mutex_);
    if (!jeu_) return false;

    const magic::Resultat resultat = jeu_->appliquer(joueur, action);
    reponse.accepte = resultat.accepte;
    reponse.json = Json::Value();
    reponse.json["accepte"] = resultat.accepte;
    reponse.json["partieTerminee"] = resultat.partieTerminee;
    reponse.json["vainqueur"] = resultat.vainqueur;
    if (!resultat.accepte) {
        reponse.json["refus"] = resultat.refus;
        reponse.json["regle"] = resultat.regle;
        Json::Value parametres(Json::objectValue);
        for (const auto& parametre : resultat.parametres) parametres[parametre.first] = parametre.second;
        reponse.json["parametres"] = parametres;
        Json::Value evenements(Json::arrayValue);
        for (const magic::Evenement& evenement : resultat.evenements) evenements.append(evenementJson(evenement));
        reponse.json["evenements"] = evenements;
        return true;
    }

    Json::Value evenements(Json::arrayValue);
    for (const magic::Evenement& evenement : resultat.evenements) evenements.append(evenementJson(evenement));
    reponse.json["evenements"] = evenements;
    reponse.json["partie"] = partieJson(*jeu_);
    return true;
}
