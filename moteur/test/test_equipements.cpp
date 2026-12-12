#include "actions/ActiverCapacite.hpp"
#include "actions/LancerSort.hpp"
#include "actions/PasserPriorite.hpp"
#include "codes/Couleurs.hpp"
#include "codes/Etapes.hpp"
#include "codes/Refus.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static int gantelet = 0;
static int ours = 0;
static int loup = 0;
static int oursDeBob = 0;

// Torch Gauntlet : « Equipped creature gets +2/+0. » et « Equip {2} »
static Etat depart() {
    Etat etat = etatDeDepart();
    etat.tour = 3;
    etat.etape = etape_principale_1;
    for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) etat.joueurs[0].mana[couleur] = 5;
    gantelet = ajouterObjet(etat, carteDuSet("Torch Gauntlet"), 0, zone_champ_de_bataille);
    ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    loup = ajouterObjet(etat, fabriquerCreature(3, 3, {}), 0, zone_champ_de_bataille);
    oursDeBob = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    return etat;
}

static void equiper(Partie& partie, int creature) {
    verifier(partie.appliquer(0, ActiverCapacite(gantelet, 1, 0, {Cible{false, creature}})).accepte, "équiper");
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
}

static int force(const Partie& partie, int objet) {
    std::vector<Caracteristiques> caracteristiques = partie.caracteristiques();
    return caracteristiques[objet].force;
}

static void lecture() {
    std::shared_ptr<const Carte> carte = carteDuSet("Torch Gauntlet");
    verifier(carte->lignesNonLues.empty() && carte->capacites.size() == 2, "statique et Equip lus");
}

// 701.3 : attaché, bonus donné ; rattaché ailleurs, le premier le perd
static void attacher() {
    Partie partie(depart());
    equiper(partie, ours);
    verifier(partie.etat().objets[gantelet].attacheA == ours && force(partie, ours) == 4, "ours 4/2");
    equiper(partie, loup);
    verifier(partie.etat().objets[gantelet].attacheA == loup && force(partie, ours) == 2 && force(partie, loup) == 5, "passé au loup");
}

static void refus() {
    Etat etat = depart();
    Resultat adverse = Partie(etat).essayer(0, ActiverCapacite(gantelet, 1, 0, {Cible{false, oursDeBob}}));
    verifier(!adverse.accepte && adverse.refus == refus_cible_controleur, "refus : créature adverse");
    etat.etape = etape_fin;
    Resultat rapide = Partie(etat).essayer(0, ActiverCapacite(gantelet, 1, 0, {Cible{false, ours}}));
    verifier(!rapide.accepte && rapide.refus == refus_sort_hors_phase, "refus : pas au moment d'un rituel");
}

// créature équipée qui meurt : équipement en jeu, détaché
static void porteurMort() {
    Etat etat = depart();
    int sort = ajouterObjet(etat, fabriquerSort(type_ephemere, "", "Destroy target creature."), 0, zone_main);
    Partie partie(etat);
    equiper(partie, ours);
    partie.appliquer(0, LancerSort(sort, 0, 0, {}, {Cible{false, ours}}));
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    const Objet& equipement = partie.etat().objets[gantelet];
    verifier(equipement.zone == zone_champ_de_bataille && equipement.attacheA == -1, "gantelet resté en jeu, détaché");
}

int main() {
    lecture();
    attacher();
    refus();
    porteurMort();
    return 0;
}
