// Vérifie le JSON de chaque route du jeu, sans serveur HTTP : JeuService est ce que les contrôleurs appellent.
// Variables d'environnement : DECKS_DIR et CARTES_DB (définies par CMake)

#include <json/json.h>

#include <iostream>
#include <string>

#include "services/JeuService.h"

static int echecs = 0;

static void verifier(bool condition, const std::string& message) {
    if (!condition) {
        std::cout << "ECHEC : " << message << std::endl;
        ++echecs;
    }
}

static bool aLesCles(const Json::Value& json, const char* const* cles) {
    for (int i = 0; cles[i] != nullptr; ++i) {
        if (!json.isMember(cles[i])) {
            std::cout << "  clé absente : " << cles[i] << std::endl;
            return false;
        }
    }
    return true;
}

static ReponseAction agir(JeuService& service, int joueur, const magic::Action& action) {
    ReponseAction reponse;
    verifier(service.appliquer(joueur, action, reponse), "une partie est en cours");
    return reponse;
}

static void testFormeDeLaPartie(JeuService& service) {
    const Json::Value partie = service.creer(false, true, 3);
    const char* const clesPartie[] = {"graine", "tour", "phase", "etape", "joueurActif", "joueurAttendu", "joueurAvecPriorite", "passesConsecutives", "modeBac",
                                      "partieTerminee", "vainqueur", "declaration", "combat", "choixEnAttente", "miseEnPlace", "declencheursEnAttente", "pile", "joueurs", nullptr};
    verifier(aLesCles(partie, clesPartie), "clés de la partie");
    verifier(partie["joueurs"].size() == 2, "deux joueurs");
    verifier(partie["etape"].asString() == "entretien" && partie["graine"].asUInt() == 3, "partie rapide, graine 3");

    const char* const clesJoueur[] = {"nom", "vie", "energie", "perdu", "terrainsJoues", "reserve", "bibliotheque", "main", "champ_de_bataille", "cimetiere", "exil", nullptr};
    verifier(aLesCles(partie["joueurs"][0], clesJoueur), "clés d'un joueur");
    verifier(partie["joueurs"][0]["main"].size() == 7 && partie["joueurs"][0]["reserve"].isMember("W"), "7 cartes en main, réserve par couleur");

    const char* const clesCarte[] = {"id", "nom", "image", "mana", "description", "engage", "degats", "force", "endurance", "capacites", "jeton", "attacheA", "controleur", "compteurs", "ligneType", "typeAffiche", "estTerrain", "estCreature", nullptr};
    verifier(aLesCles(partie["joueurs"][0]["main"][0], clesCarte), "clés d'une carte");
}

static void testEvenementsEtRefus(JeuService& service) {
    ReponseAction refus = agir(service, 1, magic::Action::passerPriorite());
    const char* const clesRefus[] = {"accepte", "refus", "regle", "parametres", "evenements", "partieTerminee", "vainqueur", nullptr};
    verifier(!refus.accepte && aLesCles(refus.json, clesRefus), "un refus donne la règle, les paramètres et son événement");
    verifier(refus.json["regle"].asString() == "pas_la_priorite" && refus.json["evenements"][0]["source"].asString() == "arbitre", "refus : pas_la_priorite, source arbitre");

    ReponseAction passe = agir(service, 0, magic::Action::passerPriorite());
    const char* const clesAcceptee[] = {"accepte", "evenements", "partie", "partieTerminee", "vainqueur", nullptr};
    verifier(passe.accepte && aLesCles(passe.json, clesAcceptee), "une action acceptée donne les événements et la nouvelle partie");
    const char* const clesEvenement[] = {"id", "cause", "source", "type", "regle", "parametres", "cr", "texte", nullptr};
    verifier(aLesCles(passe.json["evenements"][0], clesEvenement), "clés d'un événement");

    Json::Value journal;
    verifier(service.journal(journal) && journal.size() >= 4, "le journal est lisible");
    Json::Value chaine;
    verifier(service.explication(static_cast<int>(journal.size()) - 1, chaine) && chaine.size() >= 1, "l'explication d'un événement");
}

static void testUnePartieJouee(JeuService& service) {
    service.creer(false, true, 3);
    ReponseAction avance;
    verifier(service.avancer("principale1", avance) && avance.accepte, "avancer jusqu'à la phase principale 1");
    verifier(avance.json["partie"]["etape"].asString() == "principale1", "on y est");
    ReponseAction videPile;
    verifier(service.resoudre(videPile) && videPile.accepte && videPile.json["evenements"].size() == 0, "résoudre une pile vide ne fait rien");
    ReponseAction inconnue;
    verifier(!service.avancer("n_importe_quoi", inconnue), "étape inconnue");

    verifier(agir(service, 0, magic::Action::jouerTerrain(26)).accepte, "jouer un terrain");
    ReponseAction mana = agir(service, 0, magic::Action::activerCapaciteMana(26));
    verifier(mana.accepte && mana.json["partie"]["joueurs"][0]["reserve"]["W"].asInt() == 1, "un mana blanc");

    magic::Action cibleRefusee = magic::Action::lancerSort(4);
    ReponseAction refus = agir(service, 0, cibleRefusee);
    verifier(!refus.accepte && refus.json["regle"].asString() == "mana_insuffisant" && refus.json["parametres"]["manque"].asInt() == 1, "mana insuffisant : il manque 1");

    Json::Value cibles;
    verifier(service.cibles(0, 4, 0, -1, cibles) && cibles.isArray(), "les cibles d'un sort");

    ReponseAction sort = agir(service, 0, magic::Action::empiler(4));
    verifier(!sort.accepte && sort.json["regle"].asString() == "action_debug", "une action de bac à sable est refusée");
    verifier(agir(service, 0, magic::Action::passerPriorite()).accepte, "passer la priorité");
    ReponseAction abandon = agir(service, 1, magic::Action::abandonner());
    verifier(abandon.accepte && abandon.json["partieTerminee"].asBool() && abandon.json["vainqueur"].asInt() == 0, "abandon : Alice gagne");
}

static void testSauvegardeEtMiseEnPlace(JeuService& service) {
    const Json::Value partie = service.creer(false, false, 5);
    verifier(partie["etape"].asString() == "mise_en_place" && partie["miseEnPlace"]["mulligans"].size() == 2, "règles complètes : mise en place");
    const int decideur = partie["miseEnPlace"]["decideur"].asInt();
    verifier(agir(service, decideur, magic::Action::garderMain()).accepte, "garder sa main");

    Json::Value sauvegarde;
    verifier(service.sauvegarde(sauvegarde) && sauvegarde["actions"].size() == 1, "sauvegarde d'une action");
    Json::Value reprise;
    std::string erreur;
    verifier(service.reprendre(sauvegarde, reprise, erreur) && reprise["miseEnPlace"]["decideur"].asInt() == 1 - decideur, "reprise au même point");
    verifier(!service.reprendre(Json::Value(Json::arrayValue), reprise, erreur) && !erreur.empty(), "sauvegarde invalide refusée");
}

int main() {
    try {
        JeuService service;
        testFormeDeLaPartie(service);
        testEvenementsEtRefus(service);
        testUnePartieJouee(service);
        testSauvegardeEtMiseEnPlace(service);
    } catch (const std::exception& e) {
        std::cout << "EXCEPTION : " << e.what() << std::endl;
        return 1;
    }
    if (echecs == 0) std::cout << "Tous les tests passent." << std::endl;
    return echecs == 0 ? 0 : 1;
}
