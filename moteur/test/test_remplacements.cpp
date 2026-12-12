#include "actions/DeclarerAttaquants.hpp"
#include "actions/DeclarerBloqueurs.hpp"
#include "actions/JouerTerrain.hpp"
#include "actions/LancerSort.hpp"
#include "actions/PasserPriorite.hpp"
#include "cartes/LectureCapacites.hpp"
#include "codes/Couleurs.hpp"
#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

// 614.1d : terrain rapide engagé avec trois autres terrains, dégagé avec deux
static void terrainRapide() {
    Etat etat = etatDeDepart();
    int marais = ajouterObjet(etat, carteDuSet("Blooming Marsh"), 0, zone_main);
    ajouterObjet(etat, fabriquerTerrain(), 0, zone_champ_de_bataille);
    ajouterObjet(etat, fabriquerTerrain(), 0, zone_champ_de_bataille);
    ajouterObjet(etat, fabriquerTerrain(), 1, zone_champ_de_bataille);
    Partie peu(etat);
    verifier(peu.appliquer(0, JouerTerrain(marais)).accepte && !peu.etat().objets[marais].engage, "deux autres terrains : dégagé");
    ajouterObjet(etat, fabriquerTerrain(), 0, zone_champ_de_bataille);
    Partie trop(etat);
    verifier(trop.appliquer(0, JouerTerrain(marais)).accepte && trop.etat().objets[marais].engage, "trois autres terrains : engagé");
}

// assez de mana de chaque couleur pour le joueur
static void donnerMana(Etat& etat, int joueur) {
    for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) {
        etat.joueurs[joueur].mana[couleur] = 3;
    }
}

static void arriveEngagee() {
    Etat etat = etatDeDepart();
    etat.etape = etape_principale_1;
    donnerMana(etat, 0);
    int brute = ajouterObjet(etat, carteDuSet("Embraal Bruiser"), 0, zone_main);
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(brute, 0, 0)).accepte, "lancée");
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().objets[brute].zone == zone_champ_de_bataille && partie.etat().objets[brute].engage, "arrive engagée");
}

// 615 : Commencement of Festivities pendant les attaquants ; prévention finie au nettoyage
static void prevention() {
    Etat etat = etatDeDepart();
    etat.joueurActif = 1;
    etat.tour = 3;
    etat.etape = etape_attaquants;
    etat.decisionAttendue = decision_attaquants;
    etat.joueurAttendu = 1;
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    int fete = ajouterObjet(etat, carteDuSet("Commencement of Festivities"), 0, zone_main);
    donnerMana(etat, 0);
    Partie partie(etat);
    verifier(partie.appliquer(1, DeclarerAttaquants({Lien{ours, 0}})).accepte, "attaque");
    partie.appliquer(1, PasserPriorite());
    verifier(partie.appliquer(0, LancerSort(fete, 0, 0)).accepte, "prévention lancée");
    for (int i = 0; i < 40 && partie.etat().tour == 3; i++) {
        if (partie.etat().decisionAttendue == decision_bloqueurs) partie.appliquer(0, DeclarerBloqueurs({}));
        else partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
    }
    verifier(partie.etat().joueurs[0].vie == 20, "dégâts prévenus");
    verifier(partie.etat().tour == 4 && partie.etat().effets.empty(), "fin au nettoyage");
}

int main() {
    terrainRapide();
    arriveEngagee();
    prevention();
    return 0;
}
