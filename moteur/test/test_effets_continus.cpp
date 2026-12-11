#include "actions/LancerSort.hpp"
#include "actions/PasserPriorite.hpp"
#include "cartes/Jetons.hpp"
#include "cartes/LectureCapacites.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static std::shared_ptr<const Carte> avecTexte(std::vector<int> types, const std::string& texte, int force, int endurance, std::vector<int> motsCles = {}) {
    Carte carte;
    carte.types = types;
    carte.force = force;
    carte.endurance = endurance;
    carte.motsCles = motsCles;
    lireTexte(carte, texte);
    verifier(carte.lignesNonLues.empty() && !carte.capacites.empty(), "lu : " + texte);
    return std::make_shared<const Carte>(carte);
}

static Caracteristiques de(const Etat& etat, int objet) {
    return projeterPuisRelire(etat).caracteristiques()[objet];
}

static bool aLeMotCle(const Caracteristiques& c, int motCle) {
    for (int m : c.motsCles) {
        if (m == motCle) return true;
    }
    return false;
}

// Master Trinketeer : Servos et Thopters à soi ; plus rien quand il quitte le jeu
static void seigneurDesServos() {
    Etat etat = etatDeDepart();
    etat.jetons = lireJetons("data/database.sqlite");
    int maitre = ajouterObjet(etat, carteDuSet("Master Trinketeer"), 0, zone_champ_de_bataille);
    int servo = ajouterObjet(etat, etat.jetons[1], 0, zone_champ_de_bataille);
    etat.objets[servo].jeton = 1;
    int servoDeBob = ajouterObjet(etat, etat.jetons[1], 1, zone_champ_de_bataille);
    etat.objets[servoDeBob].jeton = 1;
    verifier(de(etat, servo).force == 2 && de(etat, servoDeBob).force == 1 && de(etat, maitre).force == 3, "seul le Servo d'Alice prend +1/+1");
    int sort = ajouterObjet(etat, fabriquerSort(type_ephemere, "", "Exile target creature."), 0, zone_main);
    Partie partie(etat);
    partie.appliquer(0, LancerSort(sort, 0, 0, {}, {Cible{false, maitre}}));
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(de(partie.etat(), servo).force == 1, "seigneur exilé : Servo 1/1");
}

static void autresCreatures() {
    Etat etat = etatDeDepart();
    int seigneur = ajouterObjet(etat, avecTexte({type_creature}, "Other creatures you control get +1/+1.", 2, 2), 0, zone_champ_de_bataille);
    int mienne = ajouterObjet(etat, fabriquerCreature(1, 1, {}), 0, zone_champ_de_bataille);
    int sienne = ajouterObjet(etat, fabriquerCreature(1, 1, {}), 1, zone_champ_de_bataille);
    verifier(de(etat, seigneur).force == 2 && de(etat, mienne).endurance == 2 && de(etat, sienne).endurance == 1, "autres créatures à soi seulement");
}

// mot-clé donné : un adversaire ne peut plus cibler
static void defenseTalismaniqueDonnee() {
    Etat etat = etatDeDepart();
    ajouterObjet(etat, avecTexte({type_creature}, "Artifacts you control have hexproof.", 1, 3), 1, zone_champ_de_bataille);
    int artefact = ajouterObjet(etat, fabriquerCarte({type_artefact, type_creature}, "{2}"), 1, zone_champ_de_bataille);
    verifier(aLeMotCle(de(etat, artefact), mot_cle_defense_talismanique), "défense talismanique");
    int sort = ajouterObjet(etat, fabriquerSort(type_ephemere, "", "Destroy target creature."), 0, zone_main);
    Partie partie(etat);
    verifier(partie.essayer(0, LancerSort(sort, 0, 0, {}, {Cible{false, artefact}})).refus == refus_cible_defense_talismanique, "refus : ciblage adverse");
}

// « as long as you control an artifact »
static void condition() {
    Etat etat = etatDeDepart();
    int agent = ajouterObjet(etat, avecTexte({type_creature}, "As long as you control an artifact, this creature gets +1/+0 and has deathtouch.", 2, 1), 0,
                             zone_champ_de_bataille);
    verifier(de(etat, agent).force == 2 && !aLeMotCle(de(etat, agent), mot_cle_contact_mortel), "sans artefact : rien");
    ajouterObjet(etat, fabriquerCarte({type_artefact}, "{1}"), 0, zone_champ_de_bataille);
    verifier(de(etat, agent).force == 3 && aLeMotCle(de(etat, agent), mot_cle_contact_mortel), "avec artefact : +1/+0 et contact mortel");
}

// 702.108a
static void prouesse() {
    Etat etat = etatDeDepart();
    int moine = ajouterObjet(etat, avecTexte({type_creature}, "Prowess", 1, 1, {mot_cle_prouesse}), 0, zone_champ_de_bataille);
    int sort = ajouterObjet(etat, fabriquerSort(type_ephemere, "", "You gain 1 life."), 0, zone_main);
    int creature = ajouterObjet(etat, fabriquerCreature(1, 1, {}), 0, zone_main);
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(sort, 0, 0)).accepte && partie.etat().pile.size() == 2, "prouesse déclenchée");
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(de(partie.etat(), moine).force == 2, "+1/+1");
    Partie autre(etat);
    autre.appliquer(0, LancerSort(creature, 0, 0));
    verifier(autre.etat().pile.size() == 1, "sort de créature : rien");
}

int main() {
    seigneurDesServos();
    autresCreatures();
    defenseTalismaniqueDonnee();
    condition();
    prouesse();
    return 0;
}
