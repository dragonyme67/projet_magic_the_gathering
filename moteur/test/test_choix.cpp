#include "actions/Choisir.hpp"
#include "actions/LancerSort.hpp"
#include "actions/PasserPriorite.hpp"
#include "codes/Decisions.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static int sortEn(Etat& etat, const std::string& texte) {
    return ajouterObjet(etat, fabriquerSort(type_ephemere, "", texte), 0, zone_main);
}

// lancé par Alice, les deux passent : résolution commencée
static Partie lancerPuisResoudre(const Etat& etat, int sort, std::vector<Cible> cibles, int mode = 0) {
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(sort, 0, mode, {}, cibles)).accepte, "sort lancé");
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    return partie;
}

static void verifierRefus(Partie& partie, int joueur, std::vector<int> valeurs, int refus, const std::string& message) {
    Resultat resultat = partie.appliquer(joueur, Choisir(valeurs));
    verifier(!resultat.accepte && resultat.refus == refus, message);
}

// Mind Rot : Bob choisit ses deux cartes ; puis la résolution finit
static void defausseChoisie() {
    Etat etat = etatDeDepart();
    int cartes[3];
    for (int i = 0; i < 3; i++) cartes[i] = ajouterObjet(etat, fabriquerTerrain(), 1, zone_main);
    int sort = sortEn(etat, "Target player discards two cards.");
    Partie partie = lancerPuisResoudre(etat, sort, {Cible{true, 1}});
    const ChoixEnAttente& choix = partie.etat().choix;
    verifier(choix.joueur == 1 && choix.genre == choix_defausse && choix.min == 2 && choix.max == 2 && choix.options.size() == 3, "question à Bob");
    verifier(partie.etat().joueurAttendu == 1 && partie.etat().decisionAttendue == decision_choix && partie.etat().pile.size() == 1, "sort en suspens");

    verifierRefus(partie, 0, {cartes[0], cartes[1]}, refus_pas_de_choix, "refus : pas la question d'Alice");
    verifierRefus(partie, 1, {cartes[0]}, refus_nombre_de_reponses, "refus : une seule carte");
    verifierRefus(partie, 1, {cartes[0], sort}, refus_reponse_invalide, "refus : pas une option");
    verifierRefus(partie, 1, {cartes[0], cartes[0]}, refus_reponse_invalide, "refus : deux fois la même");
    verifier(partie.appliquer(1, Choisir({cartes[0], cartes[2]})).accepte, "réponse acceptée");
    const Etat& fin = partie.etat();
    verifier(fin.objets[cartes[0]].zone == zone_cimetiere && fin.objets[cartes[1]].zone == zone_main && fin.objets[cartes[2]].zone == zone_cimetiere,
             "cartes choisies défaussées");
    verifier(fin.choix.joueur == -1 && fin.pile.empty() && fin.objets[sort].zone == zone_cimetiere, "résolution finie");
    verifier(fin.joueurAttendu == 0 && fin.decisionAttendue == decision_priorite, "priorité au joueur actif");
}

static void defausseSansQuestion() {
    Etat etat = etatDeDepart();
    int seule = ajouterObjet(etat, fabriquerTerrain(), 1, zone_main);
    int sort = sortEn(etat, "Target player discards two cards.");
    Partie partie = lancerPuisResoudre(etat, sort, {Cible{true, 1}});
    verifier(partie.etat().choix.joueur == -1 && partie.etat().objets[seule].zone == zone_cimetiere, "main entière défaussée");
}

// surveillance 2 puis pioche : l'effet suivant attend la réponse
static void surveillancePuisPioche() {
    Etat etat = etatDeDepart();
    int dessus = ajouterObjet(etat, fabriquerTerrain(), 0, zone_bibliotheque);
    int second = ajouterObjet(etat, fabriquerTerrain(), 0, zone_bibliotheque);
    ajouterObjet(etat, fabriquerTerrain(), 0, zone_bibliotheque);
    int sort = sortEn(etat, "Scry 2, then draw a card.");
    Partie partie = lancerPuisResoudre(etat, sort, {});
    const ChoixEnAttente& choix = partie.etat().choix;
    verifier(choix.genre == choix_surveillance && choix.options.size() == 2 && choix.options[0] == dessus && choix.min == 0, "deux cartes du dessus");
    verifier(partie.etat().dans(0, zone_main).empty(), "pioche pas encore faite");
    verifier(partie.appliquer(0, Choisir({dessus})).accepte, "dessus au fond");
    std::vector<int> bibliotheque = partie.etat().dans(0, zone_bibliotheque);
    verifier(partie.etat().objets[second].zone == zone_main && bibliotheque.back() == dessus, "seconde piochée, première au fond");
}

// « you may » : non, puis oui
static void ouiNon() {
    Etat etat = etatDeDepart();
    for (int i = 0; i < 2; i++) ajouterObjet(etat, fabriquerTerrain(), 0, zone_bibliotheque);
    int sort = sortEn(etat, "You may draw a card.");
    Partie partie = lancerPuisResoudre(etat, sort, {});
    verifier(partie.etat().choix.genre == choix_oui_non, "question oui ou non");
    verifier(partie.appliquer(0, Choisir({0})).accepte && partie.etat().dans(0, zone_main).empty() && partie.etat().pile.empty(), "non : rien");
    int autre = sortEn(etat, "You may draw a card.");
    Partie oui = lancerPuisResoudre(etat, autre, {});
    verifier(oui.appliquer(0, Choisir({1})).accepte && oui.etat().dans(0, zone_main).size() == 2, "oui : une carte piochée");
}

// Subtle Strike : mode 1, sa propre cible ; mode inexistant refusé
static void modes() {
    Etat etat = etatDeDepart();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    int sort = sortEn(etat, "Choose one or both \xe2\x80\x94\n\xe2\x80\xa2 Target creature gets -1/-1 until end of turn.\n\xe2\x80\xa2 Put a +1/+1 counter on target creature.");
    Partie partie(etat);
    verifier(!partie.appliquer(0, LancerSort(sort, 0, 2, {}, {Cible{false, ours}})).accepte, "refus : mode 2");
    verifier(partie.essayer(0, LancerSort(sort, 0, 2, {}, {Cible{false, ours}})).refus == refus_mode_invalide, "refus : mode invalide");
    verifier(partie.ciblesPossibles(0, sort, 1).size() == 1 && partie.ciblesPossibles(0, sort, 3).empty(), "cibles par mode");
    Partie fin = lancerPuisResoudre(etat, sort, {Cible{false, ours}}, 1);
    verifier(fin.etat().objets[ours].compteurs.size() == 1 && fin.etat().effets.empty(), "seul le mode 1 appliqué");
}

// 704.5j : Alice garde une de ses deux légendes
static void regleDesLegendes() {
    Carte carte;
    carte.numero = 7;
    carte.types = {type_legendaire, type_creature};
    carte.force = 2;
    carte.endurance = 2;
    std::shared_ptr<const Carte> legende = std::make_shared<const Carte>(carte);
    Etat etat = etatDeDepart();
    int premiere = ajouterObjet(etat, legende, 0, zone_champ_de_bataille);
    int seconde = ajouterObjet(etat, legende, 0, zone_main);
    ajouterObjet(etat, legende, 1, zone_champ_de_bataille);
    Etat avant = etat;
    avant.objets[seconde].zone = zone_pile;
    avant.objets[seconde].position = 0;
    avant.pile = {ElementPile{0, element_sort, seconde, 0, -1, 0, 0}};
    avant.passesDePriorite = 1;
    avant.joueurAttendu = 1;
    Partie partie(avant);
    verifier(partie.appliquer(1, PasserPriorite()).accepte, "légende résolue");
    const ChoixEnAttente& choix = partie.etat().choix;
    verifier(choix.joueur == 0 && choix.genre == choix_legende && choix.options.size() == 2, "Alice choisit entre ses deux légendes");
    verifier(partie.appliquer(0, Choisir({seconde})).accepte, "seconde gardée");
    verifier(partie.etat().objets[premiere].zone == zone_cimetiere && partie.etat().objets[seconde].zone == zone_champ_de_bataille, "première au cimetière");
    verifier(partie.etat().joueurAttendu == 0 && partie.etat().decisionAttendue == decision_priorite, "priorité rendue");
}

int main() {
    defausseChoisie();
    defausseSansQuestion();
    surveillancePuisPioche();
    ouiNon();
    modes();
    regleDesLegendes();
    return 0;
}
