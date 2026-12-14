#include "PartieJson.h"

#include "Paiement.h"

#include "actions/ActiverCapacite.hpp"
#include "actions/LancerSort.hpp"
#include "cartes/CapaciteActivee.hpp"
#include "cartes/CapaciteDeclenchee.hpp"
#include "cartes/CapaciteLoyaute.hpp"
#include "cartes/Equipage.hpp"
#include "cartes/CapaciteMana.hpp"
#include "cartes/LectureCapacites.hpp"
#include "codes/Couleurs.hpp"
#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "codes/Evenements.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "textes/NomsDesCodes.hpp"
#include "textes/TextesDesEvenements.hpp"
#include "textes/TextesDesRefus.hpp"

static bool aLeType(const Carte& carte, int type) {
    for (int t : carte.types) {
        if (t == type) return true;
    }
    return false;
}

static std::string coutTexte(const Cout& cout) {
    std::string texte;
    for (int i = 0; i < cout.x; ++i) texte += "{X}";
    if (cout.generique > 0) texte += "{" + std::to_string(cout.generique) + "}";
    for (int couleur = 0; couleur < nombre_de_couleurs; ++couleur) {
        for (int i = 0; i < cout.couleurs[couleur]; ++i) texte += "{" + symboleDeCouleur(couleur) + "}";
    }
    return texte;
}

// texte anglais lu par le front pour proposer les couleurs ; texte français pour l'affichage
static Json::Value capaciteManaJson(int indice, const CapaciteMana& capacite) {
    std::string symboles;
    std::string symbolesAffiches;
    const std::vector<int>& couleurs = capacite.couleurs();
    for (int i = 0; i < couleurs.size(); ++i) {
        std::string symbole = "{" + symboleDeCouleur(couleurs[i]) + "}";
        bool dernier = i + 1 == couleurs.size();
        symboles += (i == 0 ? "" : (dernier ? (couleurs.size() > 2 ? ", or " : " or ") : ", ")) + symbole;
        symbolesAffiches += (i == 0 ? "" : (dernier ? " ou " : ", ")) + symbole;
    }
    bool toutes = couleurs.size() == 5;
    Json::Value json;
    json["indice"] = indice;
    json["genre"] = "mana";
    json["texte"] = toutes ? "{T}: Add one mana of any color." : "{T}: Add " + symboles + ".";
    json["texteAffiche"] = toutes ? "{T} : Ajoutez un mana de la couleur de votre choix." : "{T} : Ajoutez " + symbolesAffiches + ".";
    json["supportee"] = true;
    json["raison"] = "";
    json["manaManquant"] = 0;
    json["energieManquante"] = 0;
    return json;
}

// mana qui manque pour lancer avec ce X, réserve et terrains libres comptés ; 0 si refusé pour une autre raison
// sort à cibles : essayé avec la première cible légale de chaque rang
static int manaManquant(const Partie& partie, const Objet& objet, int x, const std::vector<Cible>& cibles) {
    int manque = 0;
    terrainsAEngager(partie, objet.controleur, LancerSort(objet.id, x, 0, {}, cibles), manque);
    return manque;
}

// capacite : -1 pour le sort, sinon capacité activée
static std::vector<Cible> premieresCibles(const Partie& partie, const Objet& objet, int capacite = -1) {
    std::vector<Cible> cibles;
    if (objet.controleur != partie.etat().joueurAttendu) return cibles;
    for (const std::vector<Cible>& possibles : partie.ciblesPossibles(objet.controleur, objet.id, 0, capacite)) {
        if (!possibles.empty()) cibles.push_back(possibles[0]);
    }
    return cibles;
}

// plafond de X : réserve et terrains libres
// texte imprimé de même rang que la ligne oracle, sinon le texte anglais
static Json::Value capaciteActiveeJson(const Partie& partie, const Objet& objet, int indice, const CapaciteActivee& capacite) {
    std::vector<std::string> imprimees = lignes(objet.carte->texteAffiche);
    Json::Value json;
    json["indice"] = indice;
    json["genre"] = "activee";
    json["texte"] = capacite.texte();
    json["texteAffiche"] = capacite.ligne() < imprimees.size() ? imprimees[capacite.ligne()] : capacite.texte();
    json["supportee"] = true;
    json["raison"] = "";
    int manque = 0;
    if (objet.zone == zone_champ_de_bataille) {
        terrainsAEngager(partie, objet.controleur, ActiverCapacite(objet.id, indice, 0, premieresCibles(partie, objet, indice)), manque);
    }
    json["manaManquant"] = manque;
    int energie = partie.etat().joueurs[objet.controleur].energie;
    json["energieManquante"] = capacite.energie() > energie ? capacite.energie() - energie : 0;
    return json;
}

static int manaDisponible(const Etat& etat, int joueur) {
    int total = 0;
    for (int n : etat.joueurs[joueur].mana) total += n;
    for (int id : etat.dans(joueur, zone_champ_de_bataille)) {
        if (!etat.objets[id].engage && aLeType(*etat.objets[id].carte, type_terrain)) total++;
    }
    return total;
}

static Json::Value carteJson(const Partie& partie, const std::vector<Caracteristiques>& caracteristiques, int id) {
    const Etat& etat = partie.etat();
    const Objet& objet = etat.objets[id];
    const Carte& carte = *objet.carte;
    // en jeu : types et stats déduits (véhicule piloté, seigneurs) ; ailleurs : la carte
    const bool enJeu = objet.zone == zone_champ_de_bataille && id < caracteristiques.size();
    bool creature = aLeType(carte, type_creature);
    for (int type : enJeu ? caracteristiques[id].types : std::vector<int>()) creature = creature || type == type_creature;
    Json::Value json;
    json["id"] = id;
    json["nom"] = carte.nomAffiche;
    json["image"] = carte.image;
    json["mana"] = coutTexte(carte.cout);
    json["description"] = carte.texteAffiche;
    json["engage"] = objet.engage;
    json["ligneType"] = carte.typeAffiche;
    json["typeAffiche"] = carte.typeAffiche;
    json["estTerrain"] = aLeType(carte, type_terrain);
    json["estCreature"] = creature;
    // 302.6 : créature arrivée ce tour, sans célérité : ne peut ni attaquer ni utiliser {T}
    json["malDInvocation"] = creature && enJeu && caracteristiques[id].malDInvocation;
    json["degats"] = objet.degatsMarques;
    json["jeton"] = objet.jeton >= 0;
    json["attacheA"] = objet.attacheA;
    json["controleur"] = objet.controleur;

    int force = enJeu ? caracteristiques[id].force : carte.force;
    int endurance = enJeu ? caracteristiques[id].endurance : carte.endurance;
    Json::Value compteurs(Json::objectValue);
    for (const Compteur& compteur : objet.compteurs) {
        compteurs[nomDeCompteur(compteur.force, compteur.endurance)] = compteur.nombre;
    }
    if (objet.zone == zone_champ_de_bataille && carte.loyaute > 0) compteurs["loyaute"] = objet.loyaute;
    json["compteurs"] = compteurs;
    // mot-clé donné « jusqu'à la fin du tour » cité dans description
    for (const EffetContinu& effet : etat.effets) {
        if (effet.objet != id) continue;
        if (effet.genre == effet_donner_mot_cle) json["description"] = json["description"].asString() + "\n(" + nomDeMotCle(effet.motCle) + " jusqu'à la fin du tour)";
    }
    json["force"] = creature ? std::to_string(force) : "";
    json["endurance"] = creature ? std::to_string(endurance) : "";

    int manque = 0;
    int xMaximum = 0;
    if (objet.zone == zone_main && !aLeType(carte, type_terrain)) {
        std::vector<Cible> cibles = premieresCibles(partie, objet);
        manque = manaManquant(partie, objet, 0, cibles);
        xMaximum = manque > 0 ? -1 : 0;
        int plafond = manaDisponible(etat, objet.controleur);
        while (carte.cout.x > 0 && manque == 0 && xMaximum < plafond && manaManquant(partie, objet, xMaximum + 1, cibles) == 0) {
            xMaximum++;
        }
    }
    json["manaManquant"] = manque;
    json["energieManquante"] = 0;
    json["xMaximum"] = xMaximum;

    json["capacites"] = Json::Value(Json::arrayValue);
    json["equipage"] = -1;                  // force du Crew, -1 sans
    for (int i = 0; i < carte.capacites.size(); ++i) {
        const Equipage* equipage = dynamic_cast<const Equipage*>(carte.capacites[i].get());
        if (equipage) json["equipage"] = equipage->force();
        const CapaciteMana* mana = dynamic_cast<const CapaciteMana*>(carte.capacites[i].get());
        if (mana) json["capacites"].append(capaciteManaJson(i, *mana));
        const CapaciteActivee* activee = dynamic_cast<const CapaciteActivee*>(carte.capacites[i].get());
        if (activee) json["capacites"].append(capaciteActiveeJson(partie, objet, i, *activee));
        const CapaciteLoyaute* loyaute = dynamic_cast<const CapaciteLoyaute*>(carte.capacites[i].get());
        if (loyaute) {
            Json::Value l;
            std::vector<std::string> imprimees = lignes(carte.texteAffiche);
            l["indice"] = i;
            l["genre"] = "loyaute";
            l["texte"] = loyaute->texte();
            l["texteAffiche"] = loyaute->ligne() < imprimees.size() ? imprimees[loyaute->ligne()] : loyaute->texte();
            l["supportee"] = true;
            l["raison"] = "";
            l["manaManquant"] = 0;
            l["energieManquante"] = 0;
            l["cout"] = loyaute->cout();
            json["capacites"].append(l);
        }
        const CapaciteDeclenchee* declenchee = dynamic_cast<const CapaciteDeclenchee*>(carte.capacites[i].get());
        if (declenchee) {
            Json::Value d;
            std::vector<std::string> imprimees = lignes(carte.texteAffiche);
            d["indice"] = i;
            d["genre"] = "declenchee";
            d["texte"] = declenchee->texte();
            d["texteAffiche"] = declenchee->ligne() < imprimees.size() ? imprimees[declenchee->ligne()] : declenchee->texte();
            d["supportee"] = true;
            d["raison"] = "";
            d["manaManquant"] = 0;
            d["energieManquante"] = 0;
            json["capacites"].append(d);
        }
    }
    return json;
}

static bool aLeMotCle(const Caracteristiques& caracteristiques, int motCle) {
    for (int m : caracteristiques.motsCles) {
        if (m == motCle) return true;
    }
    return false;
}

// 510.1c : attaquant qui frappe dans cette étape, bloqué par au moins deux créatures en jeu, sans répartition encore
// (mêmes conditions que les règles cb_* et vr_besoin de 52_degats_de_combat.chrpp)
static bool aRepartir(const Etat& etat, const std::vector<Caracteristiques>& caracteristiques, const Attaque& attaque) {
    if (etat.decisionAttendue != decision_repartition || !attaque.repartition.empty() || attaque.attaquant >= caracteristiques.size()) return false;
    const Caracteristiques& attaquant = caracteristiques[attaque.attaquant];
    int bloqueursEnJeu = 0;
    for (int bloqueur : attaque.bloqueurs) {
        if (etat.objets[bloqueur].zone == zone_champ_de_bataille) bloqueursEnJeu++;
    }
    const bool initiative = aLeMotCle(attaquant, mot_cle_initiative);
    const bool frappe = aLeMotCle(attaquant, mot_cle_double_initiative) || (etat.etape == etape_degats_initiative) == initiative;
    return frappe && bloqueursEnJeu >= 2 && attaquant.force > 0;
}

static Json::Value joueurCible(const Etat& etat, int joueur) {
    Json::Value json;
    json["joueur"] = true;
    json["id"] = joueur;
    json["nom"] = etat.joueurs[joueur].nom;
    return json;
}

// cible d'un élément de pile : joueur, ou objet avec son nom
static Json::Value cibleJson(const Etat& etat, const Cible& cible) {
    if (cible.joueur) return joueurCible(etat, cible.id);
    Json::Value json;
    json["joueur"] = false;
    json["id"] = cible.id;
    json["nom"] = etat.objets[cible.id].carte->nomAffiche;
    return json;
}

static const char* declaration(int decision) {
    if (decision == decision_attaquants) return "attaquants";
    if (decision == decision_bloqueurs) return "bloqueurs";
    if (decision == decision_repartition) return "repartition";
    return "aucune";
}

static Json::Value joueurJson(const Partie& partie, const std::vector<Caracteristiques>& caracteristiques, int j) {
    const Etat& etat = partie.etat();
    const Joueur& joueur = etat.joueurs[j];
    Json::Value json;
    json["nom"] = joueur.nom;
    json["vie"] = joueur.vie;
    json["terrainsJoues"] = joueur.terrainsJoues;
    json["energie"] = joueur.energie;
    json["perdu"] = joueur.aPerdu;
    Json::Value reserve(Json::objectValue);
    for (int couleur = 0; couleur < nombre_de_couleurs; ++couleur) reserve[symboleDeCouleur(couleur)] = joueur.mana[couleur];
    json["reserve"] = reserve;
    json["bibliotheque"] = static_cast<int>(etat.dans(j, zone_bibliotheque).size());
    const int zones[] = {zone_main, zone_champ_de_bataille, zone_cimetiere, zone_exil};
    for (int zone : zones) {
        Json::Value cartes(Json::arrayValue);
        for (int id : etat.dans(j, zone)) cartes.append(carteJson(partie, caracteristiques, id));
        json[cleDeZone(zone)] = cartes;
    }
    return json;
}

Json::Value partieJson(const Partie& partie, unsigned graine) {
    const Etat& etat = partie.etat();
    const std::vector<Caracteristiques> caracteristiques = partie.caracteristiques();
    Json::Value json;
    json["graine"] = graine;
    json["tour"] = etat.tour;
    json["joueurActif"] = etat.joueurActif;
    json["joueurAttendu"] = etat.joueurAttendu;
    json["phase"] = cleDePhase(etat.etape);
    json["etape"] = cleDEtape(etat.etape);
    json["miseEnPlace"] = Json::nullValue;
    json["modeBac"] = false;
    json["partieTerminee"] = etat.partieTerminee;
    json["vainqueur"] = etat.vainqueur;
    json["joueurAvecPriorite"] = etat.decisionAttendue == decision_priorite ? etat.joueurAttendu : -1;
    json["passesConsecutives"] = etat.passesDePriorite;
    json["declaration"] = declaration(etat.decisionAttendue);
    json["combat"] = Json::Value(Json::arrayValue);
    for (const Attaque& attaque : etat.combat) {
        Json::Value a;
        a["attaquant"] = attaque.attaquant;
        a["cible"] = joueurCible(etat, attaque.joueur);
        if (attaque.planeswalker >= 0) {
            a["cible"]["joueur"] = false;
            a["cible"]["id"] = attaque.planeswalker;
            a["cible"]["nom"] = etat.objets[attaque.planeswalker].carte->nomAffiche;
        }
        a["bloqueurs"] = Json::Value(Json::arrayValue);
        for (int bloqueur : attaque.bloqueurs) a["bloqueurs"].append(bloqueur);
        a["aRepartir"] = aRepartir(etat, caracteristiques, attaque);
        a["pietinement"] = attaque.attaquant < caracteristiques.size() && aLeMotCle(caracteristiques[attaque.attaquant], mot_cle_pietinement);
        json["combat"].append(a);
    }
    json["choixEnAttente"] = Json::nullValue;
    if (etat.choix.joueur >= 0) {
        // options objets (défausse, surveillance, légende) : cartes montrées ; oui ou non : aucune
        Json::Value choix;
        choix["joueur"] = etat.choix.joueur;
        choix["genre"] = cleDuGenreDeChoix(etat.choix.genre);
        choix["min"] = etat.choix.min;
        choix["max"] = etat.choix.max;
        choix["source"] = etat.choix.source;
        choix["options"] = Json::Value(Json::arrayValue);
        choix["cartes"] = Json::Value(Json::arrayValue);
        for (int option : etat.choix.options) {
            choix["options"].append(option);
            // cible : joueur codé -1 - J, sans carte
            if (etat.choix.genre != choix_oui_non && etat.choix.genre != choix_fabrication && option >= 0) choix["cartes"].append(carteJson(partie, caracteristiques, option));
        }
        json["choixEnAttente"] = choix;
    }
    json["declencheursEnAttente"] = Json::Value(Json::arrayValue);
    for (const DeclencheurEnAttente& declencheur : etat.declencheurs) {
        Json::Value d;
        d["source"] = carteJson(partie, caracteristiques, declencheur.source);
        d["controleur"] = declencheur.controleur;
        const CapaciteDeclenchee* capacite = dynamic_cast<const CapaciteDeclenchee*>(etat.objets[declencheur.source].carte->capacites[declencheur.capacite].get());
        d["texte"] = capacite ? capacite->texte() : "";
        json["declencheursEnAttente"].append(d);
    }
    json["pile"] = Json::Value(Json::arrayValue);
    for (const ElementPile& element : etat.pile) {
        Json::Value e;
        e["genre"] = element.genre == element_sort ? "sort" : element.genre == element_capacite_activee ? "capacite_activee" : "capacite_declenchee";
        e["controleur"] = element.controleur;
        e["source"] = carteJson(partie, caracteristiques, element.source);
        e["x"] = element.x;
        e["capacite"] = element.capacite;
        // mode choisi d'un sort modal ; -1 sinon
        e["mode"] = element.capacite < 0 && !etat.objets[element.source].carte->modes.empty() ? element.mode : -1;
        e["cibles"] = Json::Value(Json::arrayValue);
        for (const Cible& cible : element.cibles) e["cibles"].append(cibleJson(etat, cible));
        json["pile"].append(e);
    }
    // 615 : dégâts de combat aux joueurs prévenus jusqu'à la fin du tour ; nom de la carte qui l'a fait, null sinon
    json["preventionCombat"] = Json::nullValue;
    for (const EffetContinu& effet : etat.effets) {
        if (effet.genre != effet_prevenir_combat) continue;
        const bool connue = effet.source >= 0 && effet.source < etat.objets.size();
        json["preventionCombat"] = connue ? etat.objets[effet.source].carte->nomAffiche : "";
    }
    json["joueurs"] = Json::Value(Json::arrayValue);
    for (int j = 0; j < etat.joueurs.size(); ++j) json["joueurs"].append(joueurJson(partie, caracteristiques, j));
    return json;
}

Json::Value evenementJson(const Partie& partie, int numero) {
    const Evenement& evenement = partie.journal().evenements[numero];
    const bool refus = evenement.code == evenement_refus;
    Json::Value json;
    json["id"] = numero;
    json["cause"] = evenement.cause;
    json["source"] = "moteur";
    json["type"] = refus ? "refus" : "evenement";
    json["regle"] = refus ? cleDuRefus(evenement.a) : cleDeLEvenement(evenement.code);
    json["cr"] = refus ? regleDuRefus(evenement.a) : regleDeLEvenement(evenement.code);
    json["texte"] = phraseDeLEvenement(partie.etat(), evenement);
    Json::Value parametres(Json::objectValue);
    const int valeurs[] = {evenement.a, evenement.b, evenement.c, evenement.d};
    std::vector<std::string> noms = nomsDesValeurs(evenement.code);
    for (int rang = 0; rang < noms.size(); ++rang) parametres[noms[rang]] = valeurs[rang];
    json["parametres"] = parametres;
    return json;
}

Json::Value evenementsJson(const Partie& partie, int depuis) {
    Json::Value json(Json::arrayValue);
    for (int numero = depuis; numero < partie.journal().evenements.size(); ++numero) json.append(evenementJson(partie, numero));
    return json;
}
