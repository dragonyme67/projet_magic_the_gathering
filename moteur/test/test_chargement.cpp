#include <sqlite3.h>

#include <stdexcept>

#include "cartes/Chargement.hpp"
#include "cartes/Traduction.hpp"
#include "codes/Couleurs.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Types.hpp"
#include "test/Test.hpp"

// ctest lance depuis racine du projet
static const std::string base = "data/database.sqlite";
static const std::string dossierDecks = "resources";

static bool contient(const std::vector<int>& codes, int code) {
    for (int present : codes) {
        if (present == code) {
            return true;
        }
    }
    return false;
}

static bool trouver(const Deck& deck, int numero, Carte& carte) {
    for (const std::shared_ptr<const Carte>& exemplaire : deck.cartes) {
        if (exemplaire->numero == numero) {
            carte = *exemplaire;
            return true;
        }
    }
    return false;
}

static void deuxDecksSeChargent() {
    Deck premier = chargerDeck(base, dossierDecks, "deck_1", "Alice");
    Deck second = chargerDeck(base, dossierDecks, "deck_2", "Bob");
    verifier(premier.cartes.size() == 40 && second.cartes.size() == 40, "deux decks de 40 cartes");
    verifier(premier.joueur == "Alice" && second.joueur == "Bob", "nom de joueur gardé");
}

static void creatureVolante() {
    Carte roc;
    verifier(trouver(chargerDeck(base, dossierDecks, "deck_1", "Alice"), 3, roc), "Aetherstorm Roc dans deck_1");
    verifier(roc.types.size() == 1 && contient(roc.types, type_creature), "Aetherstorm Roc : créature");
    verifier(roc.motsCles.size() == 1 && contient(roc.motsCles, mot_cle_vol), "Aetherstorm Roc : vol");
    verifier(roc.force == 3 && roc.endurance == 3, "Aetherstorm Roc : 3/3");
    verifier(roc.cout.generique == 2 && roc.cout.couleurs[couleur_blanc] == 2, "Aetherstorm Roc : {2}{W}{W}");
}

static void vehiculeLegendaire() {
    Carte souverain;
    verifier(trouver(chargerDeck(base, dossierDecks, "deck_1", "Alice"), 234, souverain), "Skysovereign dans deck_1");
    verifier(souverain.types.size() == 3 && contient(souverain.types, type_legendaire) && contient(souverain.types, type_artefact)
                 && contient(souverain.types, type_vehicule), "Skysovereign : artefact légendaire, véhicule");
    verifier(souverain.motsCles.size() == 1 && contient(souverain.motsCles, mot_cle_vol), "Skysovereign : vol, Crew ignoré");
    verifier(souverain.force == 6 && souverain.endurance == 5, "Skysovereign : 6/5");
    verifier(souverain.cout.generique == 5, "Skysovereign : {5}");
}

static void creatureAvecFabrication() {
    Carte artisan;
    verifier(trouver(chargerDeck(base, dossierDecks, "deck_2", "Bob"), 157, artisan), "Highspire Artisan dans deck_2");
    verifier(artisan.types.size() == 2 && contient(artisan.types, type_creature) && contient(artisan.types, type_artificier),
             "Highspire Artisan : créature artificier");
    verifier(artisan.motsCles.size() == 1 && contient(artisan.motsCles, mot_cle_portee), "Highspire Artisan : portée, Fabricate ignoré");
    verifier(artisan.force == 0 && artisan.endurance == 3, "Highspire Artisan : 0/3");
    verifier(artisan.cout.generique == 2 && artisan.cout.couleurs[couleur_vert] == 1, "Highspire Artisan : {2}{G}");
}

static void terrainDeBase() {
    Carte plaine;
    verifier(trouver(chargerDeck(base, dossierDecks, "deck_1", "Alice"), 250, plaine), "Plaine dans deck_1");
    verifier(plaine.types.size() == 3 && contient(plaine.types, type_de_base) && contient(plaine.types, type_terrain)
                 && contient(plaine.types, type_plaine), "Plaine : terrain de base, plaine");
    verifier(plaine.motsCles.empty(), "Plaine : aucun mot-clé");
    verifier(plaine.cout.generique == 0 && plaine.cout.couleurs == std::vector<int>(nombre_de_couleurs, 0), "Plaine : coût vide");
}

static void textesDAffichage() {
    Carte module;
    verifier(trouver(chargerDeck(base, dossierDecks, "deck_1", "Alice"), 194, module), "Animation Module dans deck_1");
    verifier(module.nom == "Animation Module", "nom anglais");
    verifier(module.nomAffiche == "Module d'animation", "nom affiché en français");
    verifier(module.typeAffiche == "Artefact", "type affiché en français");
    verifier(!module.texteAffiche.empty() && !module.image.empty(), "texte et image lus");
}

static void motsClesTraduits() {
    std::vector<int> codes = codesDesMotsCles({"Double strike", "Fabricate", "Crew", "Equip", "Flying"});
    verifier(codes == std::vector<int>{mot_cle_double_initiative, mot_cle_vol}, "double initiative lue ; Fabricate, Crew, Equip ignorés");
}

static void identifiantRefuse() {
    bool refuse = false;
    try {
        chargerDeck(base, dossierDecks, "../data/deck_1", "Alice");
    } catch (const std::invalid_argument&) {
        refuse = true;
    }
    verifier(refuse, "chemin refusé comme identifiant de deck");
}

static void deckInconnu() {
    bool refuse = false;
    try {
        chargerDeck(base, dossierDecks, "deck_99", "Alice");
    } catch (const std::invalid_argument&) {
        refuse = true;
    }
    verifier(refuse, "deck inconnu refusé");
}

static void coutGeneriqueEtCouleurs() {
    Cout cout = lireCout("{2}{R}");
    verifier(cout.generique == 2 && cout.couleurs[couleur_rouge] == 1 && cout.x == 0, "{2}{R}");
    cout = lireCout("{11}");
    verifier(cout.generique == 11, "{11} : générique à deux chiffres");
    cout = lireCout("{W}{U}{B}{R}{G}{C}");
    verifier(cout.generique == 0 && cout.couleurs == std::vector<int>(nombre_de_couleurs, 1), "{W}{U}{B}{R}{G}{C}");
}

static void coutAvecX() {
    Cout cout = lireCout("{X}{R}");
    verifier(cout.x == 1 && cout.generique == 0 && cout.couleurs[couleur_rouge] == 1, "{X}{R}");
    cout = lireCout("{X}{X}{G}");
    verifier(cout.x == 2, "{X}{X}{G} : deux X");
}

static void coutVide() {
    Cout cout = lireCout("");
    verifier(cout.generique == 0 && cout.x == 0 && cout.couleurs == std::vector<int>(nombre_de_couleurs, 0), "coût vide");
}

static void symboleInconnuRefuse() {
    bool refuse = false;
    try {
        lireCout("{2/W}");
    } catch (const std::invalid_argument&) {
        refuse = true;
    }
    verifier(refuse, "symbole inconnu refusé");
}

static std::string imageAnglaise(int numero) {
    sqlite3* connexion = nullptr;
    sqlite3_stmt* requete = nullptr;
    sqlite3_open_v2(base.c_str(), &connexion, SQLITE_OPEN_READONLY, nullptr);
    sqlite3_prepare_v2(connexion, "SELECT image_png FROM Cartes WHERE code_set = 'kld' AND langue = 'en' AND numero_collection = ?", -1,
                       &requete, nullptr);
    sqlite3_bind_text(requete, 1, std::to_string(numero).c_str(), -1, SQLITE_TRANSIENT);
    std::string image = sqlite3_step(requete) == SQLITE_ROW ? colonne(requete, 0) : "";
    sqlite3_finalize(requete);
    sqlite3_close(connexion);
    return image;
}

// deck_1 contient l'impression française ; l'image est celle de l'anglaise, plus nette
static void imageAnglaise() {
    Carte roc;
    verifier(trouver(chargerDeck(base, dossierDecks, "deck_1", "Alice"), 3, roc), "Aetherstorm Roc dans deck_1");
    verifier(roc.nomAffiche != roc.nom, "Aetherstorm Roc : nom affiché en français");
    verifier(!roc.image.empty() && roc.image == imageAnglaise(3), "Aetherstorm Roc : image anglaise");
}

int main() {
    deuxDecksSeChargent();
    creatureVolante();
    vehiculeLegendaire();
    creatureAvecFabrication();
    terrainDeBase();
    textesDAffichage();
    imageAnglaise();
    motsClesTraduits();
    identifiantRefuse();
    deckInconnu();
    coutGeneriqueEtCouleurs();
    coutAvecX();
    coutVide();
    symboleInconnuRefuse();
    return 0;
}
