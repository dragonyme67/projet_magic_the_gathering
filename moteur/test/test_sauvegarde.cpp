#include "Test.hpp"

#include "magic/Game.hpp"
#include "magic/io/SauvegardeJson.hpp"

static void testAllerRetourJson() {
    magic::Game jeu(creerDecks(40));
    jeu.lancer(9, magic::Options::reglesCompletes());
    jeu.appliquer(jeu.etat().joueurAttendu, magic::Action::garderMain());
    jeu.appliquer(jeu.etat().joueurAttendu, magic::Action::garderMain());
    jeu.appliquer(jeu.etat().joueurAttendu, magic::Action::passerPriorite());
    magic::Action sort = magic::Action::lancerSort(3, 2);
    sort.cibles.push_back(magic::Cible::deJoueur(1));
    sort.paiement = {1, 0, 0, 0, 0, 0};
    jeu.appliquer(jeu.etat().joueurAttendu, sort);
    magic::Lien lien;
    lien.de = 4;
    lien.vers = magic::Cible::deObjet(5);
    jeu.appliquer(jeu.etat().joueurAttendu, magic::Action::declarerBloqueurs({lien}));

    const magic::Sauvegarde origine = jeu.sauvegarde();
    const Json::Value json = magic::sauvegardeVersJson(origine);
    magic::Sauvegarde relue;
    std::string erreur;
    verifier(magic::sauvegardeDepuisJson(json, relue, erreur), "la sauvegarde se relit : " + erreur);
    verifier(relue.graine == 9 && relue.options.mulligan && relue.options.premierJoueur == -1, "graine et réglages");
    verifier(relue.actions.size() == origine.actions.size(), "même nombre d'actions");
    bool pareil = true;
    for (size_t i = 0; i < origine.actions.size(); ++i) {
        const magic::Action& a = origine.actions[i].action;
        const magic::Action& b = relue.actions[i].action;
        if (a.type != b.type || a.objet != b.objet || a.x != b.x || a.paiement != b.paiement || a.cibles.size() != b.cibles.size() || a.liens.size() != b.liens.size() || origine.actions[i].joueur != relue.actions[i].joueur) pareil = false;
    }
    verifier(pareil, "les actions reviennent identiques");
    verifier(relue.actions[3].action.cibles.size() == 1 && relue.actions[3].action.cibles[0].joueur && relue.actions[3].action.cibles[0].id == 1, "les cibles aussi");
    verifier(relue.actions[4].action.liens.size() == 1 && relue.actions[4].action.liens[0].de == 4 && relue.actions[4].action.liens[0].vers.id == 5, "et les liens");

    magic::Game rejeu(creerDecks(40));
    rejeu.reprendre(relue);
    verifier(rejeu.journal().size() == jeu.journal().size(), "la partie reprise a le même journal");
    verifier(rejeu.etat().etape == jeu.etat().etape && rejeu.etat().joueurAttendu == jeu.etat().joueurAttendu, "au même point");
}

static void testJsonInvalide() {
    magic::Sauvegarde sauvegarde;
    std::string erreur;
    verifier(!magic::sauvegardeDepuisJson(Json::Value(Json::arrayValue), sauvegarde, erreur) && !erreur.empty(), "un tableau n'est pas une sauvegarde");
    Json::Value incomplet(Json::objectValue);
    incomplet["graine"] = 3;
    verifier(!magic::sauvegardeDepuisJson(incomplet, sauvegarde, erreur), "il manque des champs");
}

int main() {
    testAllerRetourJson();
    testJsonInvalide();
    return resumer();
}
