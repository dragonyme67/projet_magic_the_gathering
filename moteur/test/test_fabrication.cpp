#include "actions/Choisir.hpp"
#include "actions/LancerSort.hpp"
#include "actions/PasserPriorite.hpp"
#include "cartes/Jetons.hpp"
#include "cartes/LectureCapacites.hpp"
#include "codes/GenresDeChoix.hpp"
#include "codes/Refus.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static int fabricant = 0;

// Fabricate 2 lancée et résolue, capacité résolue : question à Alice
static Partie aFabriquer() {
    Etat etat = etatDeDepart();
    etat.jetons = lireJetons("data/database.sqlite");
    Carte carte;
    carte.types = {type_creature};
    carte.force = 1;
    carte.endurance = 1;
    lireTexte(carte, "Fabricate 2 (When this creature enters, put two +1/+1 counters on it or create two 1/1 colorless Servo artifact creature tokens.)");
    verifier(carte.lignesNonLues.empty() && carte.capacites.size() == 1, "Fabricate lue");
    fabricant = ajouterObjet(etat, std::make_shared<const Carte>(carte), 0, zone_main);
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(fabricant, 0, 0)).accepte, "lancée");
    for (int i = 0; i < 4; i++) partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
    const ChoixEnAttente& choix = partie.etat().choix;
    verifier(choix.genre == choix_fabrication && choix.joueur == 0 && choix.source == fabricant && choix.options.size() == 2, "question de fabrication");
    return partie;
}

static int servos(const Etat& etat) {
    int nombre = 0;
    for (const Objet& objet : etat.objets) {
        if (objet.jeton >= 0 && objet.zone == zone_champ_de_bataille && objet.controleur == 0) nombre++;
    }
    return nombre;
}

static void marqueurs() {
    Partie partie = aFabriquer();
    verifier(partie.essayer(0, Choisir({2})).refus == refus_reponse_invalide, "refus : ni 0 ni 1");
    verifier(partie.appliquer(0, Choisir({0})).accepte, "marqueurs choisis");
    verifier(projeterPuisRelire(partie.etat()).caracteristiques()[fabricant].force == 3 && servos(partie.etat()) == 0, "3/3, pas de Servo");
    verifier(partie.etat().pile.empty() && partie.etat().choix.joueur == -1, "capacité résolue");
}

static void jetons() {
    Partie partie = aFabriquer();
    verifier(partie.appliquer(0, Choisir({1})).accepte, "Servos choisis");
    verifier(projeterPuisRelire(partie.etat()).caracteristiques()[fabricant].force == 1 && servos(partie.etat()) == 2, "1/1 et deux Servos");
}

int main() {
    marqueurs();
    jetons();
    return 0;
}
