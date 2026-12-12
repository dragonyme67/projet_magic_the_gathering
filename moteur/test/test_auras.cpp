#include "actions/LancerSort.hpp"
#include "actions/PasserPriorite.hpp"
#include "codes/Couleurs.hpp"
#include "codes/Etapes.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Refus.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static int spectacle = 0;
static int ours = 0;

// Giant Spectacle : « Enchant creature », « Enchanted creature gets +2/+1 and has menace. »
static Etat depart() {
    Etat etat = etatDeDepart();
    etat.etape = etape_principale_1;
    for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) etat.joueurs[0].mana[couleur] = 5;
    spectacle = ajouterObjet(etat, carteDuSet("Giant Spectacle"), 0, zone_main);
    ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    return etat;
}

static void resoudre(Partie& partie) {
    partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
    partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
}

// 303.4f : attachée à sa cible en arrivant ; 704.5m : au cimetière quand la créature part
static void enchanter() {
    Etat etat = depart();
    int sort = ajouterObjet(etat, fabriquerSort(type_ephemere, "", "Destroy target creature."), 0, zone_main);
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(spectacle, 0, 0, {}, {Cible{false, ours}})).accepte, "aura lancée");
    resoudre(partie);
    verifier(partie.etat().objets[spectacle].zone == zone_champ_de_bataille && partie.etat().objets[spectacle].attacheA == ours, "attachée");
    std::vector<Caracteristiques> caracteristiques = partie.caracteristiques();
    bool menace = false;
    for (int motCle : caracteristiques[ours].motsCles) menace = menace || motCle == mot_cle_menace;
    verifier(caracteristiques[ours].force == 4 && caracteristiques[ours].endurance == 3 && menace, "4/3 avec la menace");
    partie.appliquer(0, LancerSort(sort, 0, 0, {}, {Cible{false, ours}}));
    resoudre(partie);
    verifier(partie.etat().objets[spectacle].zone == zone_cimetiere, "aura au cimetière");
}

static void sansCible() {
    Resultat resultat = Partie(depart()).essayer(0, LancerSort(spectacle, 0, 0));
    verifier(!resultat.accepte, "refus : aura sans cible");
}

// 608.3b : cible partie avant la résolution : l'aura va au cimetière
static void cibleDisparue() {
    Etat etat = depart();
    int sort = ajouterObjet(etat, fabriquerSort(type_ephemere, "", "Destroy target creature."), 0, zone_main);
    Partie partie(etat);
    partie.appliquer(0, LancerSort(spectacle, 0, 0, {}, {Cible{false, ours}}));
    partie.appliquer(0, LancerSort(sort, 0, 0, {}, {Cible{false, ours}}));
    resoudre(partie);
    resoudre(partie);
    verifier(partie.etat().objets[spectacle].zone == zone_cimetiere && partie.etat().pile.empty(), "aura sans effet, au cimetière");
}

int main() {
    enchanter();
    sansCible();
    cibleDisparue();
    return 0;
}
