#include "Coups.h"

#include "Paiement.h"

#include "actions/Abandonner.hpp"
#include "actions/ActiverCapacite.hpp"
#include "actions/Piloter.hpp"
#include "actions/ActiverMana.hpp"
#include "actions/Choisir.hpp"
#include "actions/DeclarerAttaquants.hpp"
#include "actions/DeclarerBloqueurs.hpp"
#include "actions/JouerTerrain.hpp"
#include "actions/LancerSort.hpp"
#include "actions/PasserPriorite.hpp"
#include "actions/RepartirDegats.hpp"
#include "cartes/CapaciteMana.hpp"
#include "codes/Couleurs.hpp"
#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "textes/NomsDesCodes.hpp"

static const int kPassesMaximum = 200;  // garde-fou : un tour complet en demande une trentaine

// false si le champ est absent ou n'est pas un entier ; facultatif : absent accepté
static bool lireEntier(const Json::Value& corps, const char* cle, int& valeur, bool facultatif = false) {
    if (!corps.isObject() || !corps.isMember(cle)) return facultatif;
    if (!corps[cle].isInt()) return false;
    valeur = corps[cle].asInt();
    return true;
}

static int couleurDuSymbole(const std::string& symbole) {
    for (int couleur = 0; couleur < nombre_de_couleurs; ++couleur) {
        if (symboleDeCouleur(couleur) == symbole) return couleur;
    }
    return -1;
}

static Resultat refuser(int refus) {
    Resultat resultat;
    resultat.refus = refus;
    return resultat;
}

// passe la priorité jusqu'à l'étape voulue ; s'arrête avant : décision autre que la priorité, pile non vide, fin de partie
static Resultat avancer(Partie& partie, int cible) {
    Resultat resultat;
    int passes = 0;
    do {
        resultat = partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
        passes++;
    } while (resultat.accepte && partie.etat().etape != cible && partie.etat().decisionAttendue == decision_priorite &&
             partie.etat().pile.empty() && !partie.etat().partieTerminee && passes < kPassesMaximum);
    return resultat;
}

// passe la priorité jusqu'à ce que le sommet de la pile se résolve
static Resultat resoudre(Partie& partie) {
    const int taille = partie.etat().pile.size();
    Resultat resultat;
    int passes = 0;
    do {
        resultat = partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
        passes++;
    } while (resultat.accepte && partie.etat().pile.size() >= taille && taille > 0 &&
             partie.etat().decisionAttendue == decision_priorite && !partie.etat().partieTerminee && passes < 4);
    return resultat;
}

// sans couleur demandée : la première que les règles acceptent
static Resultat activerMana(Partie& partie, int joueur, int objet, int couleur) {
    if (couleur >= 0 || objet < 0 || objet >= partie.etat().objets.size()) {
        return partie.appliquer(joueur, ActiverMana(objet, couleur < 0 ? couleur_incolore : couleur));
    }
    std::vector<int> couleurs;
    for (const std::shared_ptr<const Capacite>& capacite : partie.etat().objets[objet].carte->capacites) {
        const CapaciteMana* mana = dynamic_cast<const CapaciteMana*>(capacite.get());
        if (mana) couleurs.insert(couleurs.end(), mana->couleurs().begin(), mana->couleurs().end());
    }
    for (int essai : couleurs) {
        if (partie.essayer(joueur, ActiverMana(objet, essai)).accepte) return partie.appliquer(joueur, ActiverMana(objet, essai));
    }
    return partie.appliquer(joueur, ActiverMana(objet, couleurs.empty() ? couleur_incolore : couleurs[0]));
}

// [{"de": <objet>, "joueur": <booléen>, "vers": <entier>}] ; planeswalker attaqué : pas encore géré
// "joueur": false : vers un objet (planeswalker attaqué), rangé dans versDesObjets
static bool lireLiens(const Json::Value& corps, std::vector<Lien>& liens, std::vector<Lien>& versDesObjets) {
    if (!corps["liens"].isArray()) return false;
    for (const Json::Value& json : corps["liens"]) {
        if (!json.isObject() || !json["de"].isInt() || !json["vers"].isInt()) return false;
        const bool versUnObjet = json.isMember("joueur") && !json["joueur"].asBool();
        (versUnObjet ? versDesObjets : liens).push_back(Lien{json["de"].asInt(), json["vers"].asInt()});
    }
    return true;
}

// paiement automatique : engage d'abord les terrains qu'il faut, seulement si l'action devient payable ;
// même terrains engagés, pas assez : refus sans passer par le moteur, mana manquant compté avec les terrains libres
static bool engagerLesTerrains(Partie& partie, int joueur, const Action& action, Resultat& refus) {
    int manque = 0;
    std::vector<Engagement> engagements = terrainsAEngager(partie, joueur, action, manque);
    if (manque > 0) {
        refus = refuser(refus_mana_insuffisant);
        refus.valeurDuRefus = manque;
        return false;
    }
    for (const Engagement& engagement : engagements) partie.appliquer(joueur, ActiverMana(engagement.objet, engagement.couleur));
    return true;
}

static bool lireCibles(const Json::Value& corps, std::vector<Cible>& cibles, std::string& erreur) {
    for (const Json::Value& cible : corps["cibles"]) {
        if (!cible.isObject() || !cible["id"].isInt()) {
            erreur = "Chaque cible : {\"joueur\": <booléen>, \"id\": <entier>}";
            return false;
        }
        cibles.push_back(Cible{cible["joueur"].asBool(), cible["id"].asInt()});
    }
    return true;
}

static Resultat activer(Partie& partie, int joueur, int objet, const Json::Value& corps, std::string& erreur) {
    int capacite = 0;
    int x = 0;
    std::vector<Cible> cibles;
    if (!lireEntier(corps, "capacite", capacite) || !lireEntier(corps, "x", x, true) || !lireCibles(corps, cibles, erreur)) {
        if (erreur.empty()) erreur = "\"capacite\" (indice dans carte.capacites) et \"x\" sont des entiers.";
        return Resultat();
    }
    ActiverCapacite action(objet, capacite, x, cibles);
    Resultat refus;
    if (!engagerLesTerrains(partie, joueur, action, refus)) return refus;
    return partie.appliquer(joueur, action);
}

static Resultat lancer(Partie& partie, int joueur, int objet, const Json::Value& corps, std::string& erreur) {
    int x = 0;
    int mode = 0;
    if (!lireEntier(corps, "x", x, true) || !lireEntier(corps, "mode", mode, true)) {
        erreur = "\"x\" et \"mode\" sont des entiers.";
        return Resultat();
    }
    std::vector<Cible> cibles;
    if (!lireCibles(corps, cibles, erreur)) return Resultat();
    std::vector<int> paiement;
    if (!corps["paiement"].isObject()) {
        Resultat refus;
        if (!engagerLesTerrains(partie, joueur, LancerSort(objet, x, mode, {}, cibles), refus)) return refus;
    } else {
        paiement = std::vector<int>(nombre_de_couleurs, 0);
        for (int couleur = 0; couleur < nombre_de_couleurs; ++couleur) {
            const Json::Value& quantite = corps["paiement"][symboleDeCouleur(couleur)];
            if (quantite.isInt()) paiement[couleur] = quantite.asInt();
        }
    }
    return partie.appliquer(joueur, LancerSort(objet, x, mode, paiement, cibles));
}

static Resultat repartir(Partie& partie, int joueur, int attaquant, const Json::Value& corps, std::string& erreur) {
    if (!corps["quantites"].isArray()) {
        erreur = "Corps attendu : {\"joueur\": <entier>, \"objet\": <attaquant>, \"quantites\": [<entier>, ...]}";
        return Resultat();
    }
    // quantités dans l'ordre des bloqueurs ; surplus piétiné calculé par les règles
    // 0 omis : un bloqueur qui a quitté le jeu ne peut rien recevoir, le nommer serait refusé
    std::vector<int> bloqueurs;
    for (const Attaque& attaque : partie.etat().combat) {
        if (attaque.attaquant == attaquant) bloqueurs = attaque.bloqueurs;
    }
    std::map<int, int> parBloqueur;
    for (int rang = 0; rang < bloqueurs.size() && rang < corps["quantites"].size(); ++rang) {
        int quantite = corps["quantites"][rang].asInt();
        if (quantite != 0) parBloqueur[bloqueurs[rang]] = quantite;
    }
    return partie.appliquer(joueur, RepartirDegats(attaquant, parBloqueur));
}

Resultat jouerRequete(Partie& partie, const std::string& route, const Json::Value& corps, std::string& erreur) {
    if (route == "avancer") {
        int cible = -1;
        for (int etape = 0; etape <= etape_nettoyage; ++etape) {
            if (corps.isObject() && corps["jusqua"].isString() && corps["jusqua"].asString() == cleDEtape(etape)) cible = etape;
        }
        if (cible < 0) {
            erreur = "Corps attendu : {\"jusqua\": \"entretien|pioche|principale1|debut_combat|attaquants|bloqueurs|degats|fin_combat|principale2|fin\"}";
            return Resultat();
        }
        return avancer(partie, cible);
    }
    if (route == "resoudre") return resoudre(partie);

    int joueur = 0;
    if (!lireEntier(corps, "joueur", joueur)) {
        erreur = "Corps attendu : {\"joueur\": <entier>, ...}";
        return Resultat();
    }
    if (route == "passer-priorite") return partie.appliquer(joueur, PasserPriorite());
    if (route == "abandonner") return partie.appliquer(joueur, Abandonner());
    if (route == "choisir") {
        std::vector<int> valeurs;
        for (const Json::Value& valeur : corps["choix"]) {
            if (!valeur.isInt()) {
                erreur = "\"choix\" : liste d'entiers pris dans choixEnAttente.options";
                return Resultat();
            }
            valeurs.push_back(valeur.asInt());
        }
        return partie.appliquer(joueur, Choisir(valeurs));
    }
    if (route == "attaquer" || route == "bloquer") {
        std::vector<Lien> liens;
        std::vector<Lien> versDesObjets;
        if (!lireLiens(corps, liens, versDesObjets)) {
            erreur = "Corps attendu : {\"joueur\": <entier>, \"liens\": [{\"de\": <objet>, \"joueur\": <booléen>, \"vers\": <entier>}]}";
            return Resultat();
        }
        if (route == "bloquer") {
            liens.insert(liens.end(), versDesObjets.begin(), versDesObjets.end());
            return partie.appliquer(joueur, DeclarerBloqueurs(liens));
        }
        return partie.appliquer(joueur, DeclarerAttaquants(liens, versDesObjets));
    }

    int objet = 0;
    const bool avecObjet = lireEntier(corps, "objet", objet);
    if (route == "jouer-terrain" || route == "lancer" || route == "mana" || route == "repartir-degats" || route == "activer-capacite" || route == "piloter") {
        if (!avecObjet) {
            erreur = "Corps attendu : {\"joueur\": <entier>, \"objet\": <entier>, ...}";
            return Resultat();
        }
    }
    if (route == "piloter") {
        std::vector<int> equipage;
        for (const Json::Value& membre : corps["equipage"]) {
            if (!membre.isInt()) {
                erreur = "Corps attendu : {\"joueur\": <entier>, \"objet\": <véhicule>, \"equipage\": [<créature>, ...]}";
                return Resultat();
            }
            equipage.push_back(membre.asInt());
        }
        return partie.appliquer(joueur, Piloter(objet, equipage));
    }
    if (route == "jouer-terrain") return partie.appliquer(joueur, JouerTerrain(objet));
    if (route == "lancer") return lancer(partie, joueur, objet, corps, erreur);
    if (route == "activer-capacite") return activer(partie, joueur, objet, corps, erreur);
    if (route == "repartir-degats") return repartir(partie, joueur, objet, corps, erreur);
    if (route == "mana") {
        int couleur = -1;
        if (corps["mana"].isString()) {
            couleur = couleurDuSymbole(corps["mana"].asString());
            if (couleur < 0) {
                erreur = "\"mana\" : W, U, B, R, G ou C (facultatif).";
                return Resultat();
            }
        }
        return activerMana(partie, joueur, objet, couleur);
    }
    // bac à sable, mise en place, capacités, choix, équipage : actions à venir
    return refuser(refus_pas_encore_gere);
}
