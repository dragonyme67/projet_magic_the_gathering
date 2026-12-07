#pragma once

#include <json/json.h>

#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "magic/Game.hpp"
#include "magic/io/DeckRepository.hpp"

struct ReponseAction {
    bool accepte = false;
    Json::Value json;
};

// "main", "champ_de_bataille"... ; false si la clé est inconnue
bool zoneDepuisCle(const std::string& cle, magic::Zone& zone);

class JeuService {
public:
    JeuService();

    // bac : actions de bac à sable autorisées ; rapide : Alice commence et pas de mulligan (sinon tirage au sort et mulligan).
    // Un deck invalide : std::invalid_argument avec l'explication
    Json::Value creer(bool bac, bool rapide, unsigned graine);

    // passe la priorité jusqu'à l'étape (clé : entretien, pioche, principale1, debut_combat, attaquants, bloqueurs, degats, fin_combat, principale2, fin)
    // false si aucune partie ou clé inconnue
    bool avancer(const std::string& cle, ReponseAction& reponse);

    // les joueurs passent la priorité jusqu'à ce que le sommet de la pile se résolve ; false si aucune partie
    bool resoudre(ReponseAction& reponse);

    // false si aucune partie
    bool sauvegarde(Json::Value& resultat);
    // false avec l'explication si la sauvegarde est invalide
    bool reprendre(const Json::Value& sauvegarde, Json::Value& resultat, std::string& erreur);

    // false si aucune partie
    bool etat(Json::Value& resultat);

    // false si aucune partie
    bool journal(Json::Value& resultat);
    // chaîne de causes de l'événement, de la cause initiale à l'événement
    bool explication(int id, Json::Value& resultat);

    // pour chaque « target » du sort, les cibles légales ; false si aucune partie
    bool cibles(magic::JoueurId joueur, magic::ObjetId objet, int mode, int capacite, Json::Value& resultat);

    // false si aucune partie ; refus du moteur : reponse.accepte == false
    bool appliquer(magic::JoueurId joueur, const magic::Action& action, ReponseAction& reponse);

private:
    void remplir(const magic::Resultat& resultat, ReponseAction& reponse);
    std::vector<magic::Deck> chargerLesDecks();

    std::mutex mutex_;
    magic::DeckRepository decks_;
    std::unique_ptr<magic::Game> jeu_;
};
