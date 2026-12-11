// une partie jouée action par action jusqu'à la victoire d'Alice
#include "actions/ActiverMana.hpp"
#include "actions/DeclarerAttaquants.hpp"
#include "actions/DeclarerBloqueurs.hpp"
#include "actions/JouerTerrain.hpp"
#include "actions/LancerSort.hpp"
#include "actions/PasserPriorite.hpp"
#include "cartes/LectureCapacites.hpp"
#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "codes/Refus.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static int montagne = 0;
static int geant = 1;
static int oursDeBob = 2;

static std::shared_ptr<const Carte> creatureACout(int force, int endurance, const std::string& cout) {
    Carte carte = *fabriquerCreature(force, endurance, {});
    carte.cout = lireCout(cout);
    return std::make_shared<const Carte>(carte);
}

static std::shared_ptr<const Carte> montagneDeBase() {
    Carte carte;
    carte.types = {type_de_base, type_terrain, type_montagne};
    carte.capacites = lireCapacites("", carte.types);
    return std::make_shared<const Carte>(carte);
}

// Alice : une montagne et un géant 6/6 à {R} en main ; Bob : un ours 2/2 en main, rien pour le lancer ; bibliothèques de 10 terrains
static Etat depart() {
    Etat etat = etatDeDepart();
    montagne = ajouterObjet(etat, montagneDeBase(), 0, zone_main);
    geant = ajouterObjet(etat, creatureACout(6, 6, "{R}"), 0, zone_main);
    oursDeBob = ajouterObjet(etat, creatureACout(2, 2, "{1}{G}"), 1, zone_main);
    for (int carte = 0; carte < 10; carte++) {
        ajouterObjet(etat, fabriquerTerrain(), 0, zone_bibliotheque);
        ajouterObjet(etat, fabriquerTerrain(), 1, zone_bibliotheque);
    }
    return etat;
}

static void accepte(Partie& partie, int joueur, const Action& action, const std::string& message) {
    Resultat resultat = partie.appliquer(joueur, action);
    verifier(resultat.accepte, message + " (refus " + std::to_string(resultat.refus) + ")");
}

// Alice attaque avec le géant dès qu'il le peut ; Bob ne bloque jamais ; sinon on passe
static void jouerUneDecision(Partie& partie) {
    const Etat& etat = partie.etat();
    int joueur = etat.joueurAttendu;
    if (etat.decisionAttendue == decision_attaquants) {
        bool peutAttaquer = joueur == 0 && etat.objets[geant].zone == zone_champ_de_bataille && etat.objets[geant].arriveAuTour < etat.tour;
        std::vector<Lien> attaques;
        if (peutAttaquer) {
            attaques.push_back(Lien{geant, 1});
        }
        accepte(partie, joueur, DeclarerAttaquants(attaques), "déclaration des attaquants");
    } else if (etat.decisionAttendue == decision_bloqueurs) {
        accepte(partie, joueur, DeclarerBloqueurs({}), "aucun bloqueur");
    } else {
        accepte(partie, joueur, PasserPriorite(), "passe");
    }
}

int main() {
    Partie partie(depart());
    accepte(partie, 0, JouerTerrain(montagne), "Alice joue sa montagne");
    accepte(partie, 0, ActiverMana(montagne, couleur_rouge), "Alice engage sa montagne");
    accepte(partie, 0, LancerSort(geant, 0, 0), "Alice lance le géant");
    Resultat ours = partie.essayer(1, LancerSort(oursDeBob, 0, 0));
    verifier(!ours.accepte && ours.refus == refus_pas_ta_priorite, "Bob ne peut pas répondre sans priorité");
    accepte(partie, 0, PasserPriorite(), "Alice passe");
    accepte(partie, 1, PasserPriorite(), "Bob passe : le géant se résout");
    verifier(partie.etat().objets[geant].zone == zone_champ_de_bataille, "géant en jeu au tour 1");

    for (int decisions = 0; decisions < 500 && !partie.etat().partieTerminee; decisions++) {
        jouerUneDecision(partie);
    }

    const Etat& fin = partie.etat();
    verifier(fin.partieTerminee, "partie terminée");
    verifier(fin.vainqueur == 0 && fin.joueurs[1].aPerdu && !fin.joueurs[0].aPerdu, "Alice gagne");
    verifier(fin.joueurs[1].vie <= 0 && fin.joueurs[0].vie == 20, "Bob tombé à 0 en quatre attaques, Alice intacte");
    verifier(fin.tour == 9 && fin.etape == etape_degats, "victoire aux dégâts du tour 9");
    Resultat apres = partie.appliquer(1, PasserPriorite());
    verifier(!apres.accepte && apres.refus == refus_partie_terminee, "plus rien n'est accepté");
    return 0;
}
