#include "actions/LancerSort.hpp"
#include "actions/PasserPriorite.hpp"
#include "cartes/Jetons.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static Etat etatAvecJetons() {
    Etat etat = etatDeDepart();
    etat.jetons = lireJetons("data/database.sqlite");
    for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) etat.joueurs[0].mana[couleur] = 5;
    return etat;
}

static Etat resoudre(const Etat& etat, int sort) {
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(sort, 0, 0)).accepte, "sort lancé");
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    return partie.etat();
}

static void catalogue() {
    std::vector<std::shared_ptr<const Carte>> jetons = lireJetons("data/database.sqlite");
    verifier(jetons.size() == 3, "Beast, Servo, Thopter : une carte par nom");
    bool thopterVolant = false;
    for (const std::shared_ptr<const Carte>& carte : jetons) {
        bool thopter = false;
        for (int type : carte->types) thopter = thopter || type == type_thopter;
        for (int motCle : carte->motsCles) thopterVolant = thopterVolant || (thopter && motCle == mot_cle_vol);
    }
    verifier(thopterVolant, "le Thopter vole");
}

// Servo Exhibition : deux Servos 1/1, nouveaux objets à la suite, mal d'invocation
static void creerDesServos() {
    Etat etat = etatAvecJetons();
    int sort = ajouterObjet(etat, carteDuSet("Servo Exhibition"), 0, zone_main);
    Etat fin = resoudre(etat, sort);
    verifier(fin.objets.size() == etat.objets.size() + 2, "deux objets créés");
    for (int id = sort + 1; id < fin.objets.size(); id++) {
        const Objet& servo = fin.objets[id];
        verifier(servo.id == id && servo.jeton >= 0 && servo.zone == zone_champ_de_bataille && servo.controleur == 0 && servo.proprietaire == 0, "Servo d'Alice en jeu");
        Caracteristiques c = projeterPuisRelire(fin).caracteristiques()[id];
        verifier(c.force == 1 && c.endurance == 1 && c.malDInvocation, "1/1 avec mal d'invocation");
    }
}

static void thopterVolant() {
    Etat etat = etatAvecJetons();
    int sort = ajouterObjet(etat, fabriquerSort(type_rituel, "", "Create a 1/1 colorless Thopter artifact creature token with flying."), 0, zone_main);
    Etat fin = resoudre(etat, sort);
    Caracteristiques c = projeterPuisRelire(fin).caracteristiques()[sort + 1];
    verifier(c.motsCles.size() == 1 && c.motsCles[0] == mot_cle_vol, "Thopter volant");
}

// 704.5d : jeton détruit : va au cimetière puis n'existe plus
static void jetonQuiQuitteLeJeu() {
    Etat etat = etatAvecJetons();
    int servo = ajouterObjet(etat, etat.jetons[1], 1, zone_champ_de_bataille);
    etat.objets[servo].jeton = 1;
    int sort = ajouterObjet(etat, fabriquerSort(type_ephemere, "", "Destroy target creature."), 0, zone_main);
    Partie partie(etat);
    partie.appliquer(0, LancerSort(sort, 0, 0, {}, {Cible{false, servo}}));
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().objets[servo].zone == zone_nulle_part && partie.etat().dans(1, zone_cimetiere).empty(), "jeton disparu");
}

int main() {
    catalogue();
    creerDesServos();
    thopterVolant();
    jetonQuiQuitteLeJeu();
    return 0;
}
