#include "actions/ActiverMana.hpp"
#include "actions/PasserPriorite.hpp"
#include "cartes/Chargement.hpp"
#include "cartes/LectureCapacites.hpp"
#include "codes/Couleurs.hpp"
#include "codes/Etapes.hpp"
#include "codes/Evenements.hpp"
#include "codes/Refus.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static std::vector<int> couleursLues(const std::string& ligne) {
    std::shared_ptr<const CapaciteMana> capacite = lireCapaciteMana(ligne);
    verifier(capacite != nullptr, "ligne lue : " + ligne);
    return capacite->couleurs();
}

static void lectureDesCapacitesDeMana() {
    verifier(couleursLues("{T}: Add {G}.") == std::vector<int>{couleur_vert}, "une couleur");
    verifier(couleursLues("{T}: Add {C}.") == std::vector<int>{couleur_incolore}, "incolore");
    verifier(couleursLues("{T}: Add {R} or {G}.") == std::vector<int>{couleur_rouge, couleur_vert}, "deux couleurs au choix");
    verifier(couleursLues("{T}: Add {W}, {U}, or {B}.") == std::vector<int>{couleur_blanc, couleur_bleu, couleur_noir}, "trois couleurs au choix");
    verifier(couleursLues("{T}: Add one mana of any color.").size() == 5, "n'importe quelle couleur : cinq couleurs");
    verifier(lireCapaciteMana("{T}: Add {R}{R}.") == nullptr, "deux manas : pas lu");
    verifier(couleursLues("{1}, {T}: Add one mana of any color.").size() == 5, "coût en mana");
    verifier(couleursLues("{T}, Pay {E}: Add one mana of any color.").size() == 5, "coût en énergie");
    verifier(lireCapaciteMana("+1: Add {R}{R}.") == nullptr, "loyauté : pas lue");
}

static void capaciteImpliciteDesTerrainsDeBase() {
    std::vector<int> foret = {type_de_base, type_terrain, type_foret};
    std::vector<std::shared_ptr<const Capacite>> capacites = lireCapacites("({T}: Add {G}.)", foret);
    verifier(capacites.size() == 1, "forêt : une capacité, texte de rappel ignoré");
    verifier(capaciteImplicite(type_foret)->couleurs() == std::vector<int>{couleur_vert}, "forêt : vert");
    verifier(capaciteImplicite(type_terrain) == nullptr, "terrain sans type de base : rien d'implicite");
}

static void lignesSansManaIgnorees() {
    std::string aetherHub = "When this land enters, you get {E} (an energy counter).\n{T}: Add {C}.\n{T}, Pay {E}: Add one mana of any color.";
    verifier(lireCapacites(aetherHub, {type_terrain}).size() == 2, "Aether Hub : deux capacités de mana");
}

static void manaPayeEnEnergie() {
    Etat etat = etatDeDepart();
    int hub = ajouterObjet(etat, carteDuSet("Aether Hub"), 0, zone_champ_de_bataille);
    Partie sansEnergie(etat);
    verifier(sansEnergie.appliquer(0, ActiverMana(hub, couleur_rouge)).refus == refus_energie_manquante, "rouge sans {E} : refusé");
    etat.joueurs[0].energie = 1;
    Partie partie(etat);
    verifier(partie.appliquer(0, ActiverMana(hub, couleur_rouge)).accepte, "rouge avec {E}");
    verifier(partie.etat().joueurs[0].energie == 0 && partie.etat().joueurs[0].mana[couleur_rouge] == 1, "{E} payé, rouge en réserve");
}

static void terrainsDeBaseDuDeckOntLeurCapacite() {
    Deck deck = chargerDeck("data/database.sqlite", "resources", "deck_1", "Alice");
    int terrains = 0;
    for (const std::shared_ptr<const Carte>& carte : deck.cartes) {
        for (int type : carte->types) {
            if (type == type_de_base) {
                terrains++;
                verifier(carte->capacites.size() == 1, carte->nom + " : une capacité de mana");
            }
        }
    }
    verifier(terrains > 0, "deck_1 contient des terrains de base");
}

static int plaineDAlice = 0;
static int plaineDeBob = 1;
static int bicolore = 2;
static int plaineEnMain = 3;
static int ours = 4;

static std::shared_ptr<const Carte> terrainRougeOuVert() {
    Carte carte;
    carte.types = {type_terrain};
    carte.capacites = lireCapacites("{T}: Add {R} or {G}.", carte.types);
    return std::make_shared<const Carte>(carte);
}

static std::shared_ptr<const Carte> creatureDeMana() {
    Carte carte = *fabriquerCreature(1, 1, {});
    carte.capacites = lireCapacites("{T}: Add {G}.", carte.types);
    return std::make_shared<const Carte>(carte);
}

static Etat avecTerrains() {
    Etat etat = etatDeDepart();
    plaineDAlice = ajouterObjet(etat, fabriquerTerrain(), 0, zone_champ_de_bataille);
    plaineDeBob = ajouterObjet(etat, fabriquerTerrain(), 1, zone_champ_de_bataille);
    bicolore = ajouterObjet(etat, terrainRougeOuVert(), 0, zone_champ_de_bataille);
    plaineEnMain = ajouterObjet(etat, fabriquerTerrain(), 0, zone_main);
    ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    return etat;
}

static void verifierRefus(const Etat& etat, int joueur, int objet, int couleur, int refus, const std::string& message) {
    Partie partie(etat);
    Resultat resultat = partie.appliquer(joueur, ActiverMana(objet, couleur));
    verifier(!resultat.accepte && resultat.refus == refus, message);
    verifier(partie.etat().objets[objet].engage == etat.objets[objet].engage, message + " : engagement inchangé");
    verifier(partie.etat().joueurs[joueur].mana == etat.joueurs[joueur].mana, message + " : réserve inchangée");
}

static void terrainEngageAjouteSonMana() {
    Partie partie(avecTerrains());
    Resultat resultat = partie.appliquer(0, ActiverMana(plaineDAlice, couleur_blanc));
    verifier(resultat.accepte, "mana activé");
    verifier(partie.etat().objets[plaineDAlice].engage, "plaine engagée");
    verifier(partie.etat().joueurs[0].mana[couleur_blanc] == 1, "un blanc en réserve");
    verifier(partie.etat().joueurAttendu == 0, "Alice garde la priorité");
    const std::vector<Evenement>& evenements = partie.journal().evenements;
    const Evenement& engage = evenements[evenements.size() - 2];
    const Evenement& mana = evenements.back();
    verifier(engage.code == evenement_engage && engage.a == plaineDAlice, "engagement noté au journal");
    verifier(mana.code == evenement_mana_ajoute && mana.cause == -1 && mana.a == 0 && mana.b == couleur_blanc && mana.c == 1,
             "mana noté au journal");
}

static void couleurChoisie() {
    Partie partie(avecTerrains());
    verifier(partie.appliquer(0, ActiverMana(bicolore, couleur_vert)).accepte, "terrain bicolore : vert choisi");
    verifier(partie.etat().joueurs[0].mana[couleur_vert] == 1 && partie.etat().joueurs[0].mana[couleur_rouge] == 0, "seul le vert ajouté");
}

static void manaSAccumule() {
    Etat etat = avecTerrains();
    etat.joueurs[0].mana[couleur_blanc] = 2;
    Partie partie(etat);
    partie.appliquer(0, ActiverMana(plaineDAlice, couleur_blanc));
    verifier(partie.etat().joueurs[0].mana[couleur_blanc] == 3, "mana ajouté à la réserve existante");
}

static void passesRepartentAZero() {
    Etat etat = avecTerrains();
    etat.passesDePriorite = 1;
    Partie partie(etat);
    partie.appliquer(0, ActiverMana(plaineDAlice, couleur_blanc));
    verifier(partie.etat().passesDePriorite == 0, "mana activé : passes à 0");
}

static void terrainArriveCeTourPermis() {
    Etat etat = avecTerrains();
    etat.objets[plaineDAlice].arriveAuTour = 1;
    Partie partie(etat);
    verifier(partie.appliquer(0, ActiverMana(plaineDAlice, couleur_blanc)).accepte, "terrain joué ce tour : pas de mal d'invocation");
}

static void reserveVideeEnChangeantDEtape() {
    Etat etat = avecTerrains();
    etat.joueurs[0].mana = {1, 0, 0, 2, 0, 1};
    etat.joueurs[1].mana = {0, 3, 0, 0, 0, 0};
    Partie partie(etat);
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().etape == etape_debut_combat, "étape suivante");
    std::vector<int> vide(nombre_de_couleurs, 0);
    verifier(partie.etat().joueurs[0].mana == vide && partie.etat().joueurs[1].mana == vide, "réserves vidées");
}

static void reserveGardeeDansLEtape() {
    Etat etat = avecTerrains();
    etat.joueurs[1].mana[couleur_bleu] = 1;
    Partie partie(etat);
    partie.appliquer(0, PasserPriorite());
    verifier(partie.etat().joueurs[1].mana[couleur_bleu] == 1, "une passe seule : réserve gardée");
}

static void refusPasTaPriorite() {
    verifierRefus(avecTerrains(), 1, plaineDeBob, couleur_blanc, refus_pas_ta_priorite, "refus : Bob sans priorité");
}

static void refusPasEnJeu() {
    Etat etat = avecTerrains();
    verifierRefus(etat, 0, plaineEnMain, couleur_blanc, refus_mana_pas_en_jeu, "refus : terrain en main");
    verifierRefus(etat, 0, plaineDeBob, couleur_blanc, refus_mana_pas_en_jeu, "refus : terrain de l'adversaire");
}

static void refusAucuneCapacite() {
    verifierRefus(avecTerrains(), 0, ours, couleur_vert, refus_mana_aucune_capacite, "refus : créature sans capacité de mana");
}

static void refusCouleurImpossible() {
    Etat etat = avecTerrains();
    verifierRefus(etat, 0, plaineDAlice, couleur_vert, refus_mana_couleur_impossible, "refus : plaine ne produit pas de vert");
    verifierRefus(etat, 0, bicolore, couleur_blanc, refus_mana_couleur_impossible, "refus : bicolore ne produit pas de blanc");
}

static void refusDejaEngage() {
    Etat etat = avecTerrains();
    etat.objets[plaineDAlice].engage = true;
    verifierRefus(etat, 0, plaineDAlice, couleur_blanc, refus_mana_deja_engage, "refus : terrain déjà engagé");
}

static void refusMalDInvocation() {
    Etat etat = avecTerrains();
    int elfe = ajouterObjet(etat, creatureDeMana(), 0, zone_champ_de_bataille);
    etat.objets[elfe].arriveAuTour = 1;
    verifierRefus(etat, 0, elfe, couleur_vert, refus_mana_mal_d_invocation, "refus : créature arrivée ce tour");
    etat.objets[elfe].arriveAuTour = 0;
    Partie partie(etat);
    verifier(partie.appliquer(0, ActiverMana(elfe, couleur_vert)).accepte, "créature arrivée avant : mana permis");
}

int main() {
    lectureDesCapacitesDeMana();
    capaciteImpliciteDesTerrainsDeBase();
    lignesSansManaIgnorees();
    manaPayeEnEnergie();
    terrainsDeBaseDuDeckOntLeurCapacite();
    terrainEngageAjouteSonMana();
    couleurChoisie();
    manaSAccumule();
    passesRepartentAZero();
    terrainArriveCeTourPermis();
    reserveVideeEnChangeantDEtape();
    reserveGardeeDansLEtape();
    refusPasTaPriorite();
    refusPasEnJeu();
    refusAucuneCapacite();
    refusCouleurImpossible();
    refusDejaEngage();
    refusMalDInvocation();
    return 0;
}
