#include "ReglesREGLES.hh"
#include "codes/MotsCles.hpp"
#include "codes/Zones.hpp"
#include "store/Projection.hpp"
#include "test/Test.hpp"

static bool contient(const std::vector<int>& codes, int code) {
    for (int present : codes) {
        if (present == code) {
            return true;
        }
    }
    return false;
}

static void statsImprimees() {
    Etat etat = etatDeDepart();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 3, {}), 0, zone_champ_de_bataille);
    Caracteristiques relues = projeterPuisRelire(etat).caracteristiques()[ours];
    verifier(relues.force == 2 && relues.endurance == 3, "stats imprimées");
}

static void statsAvecCompteurs() {
    Etat etat = etatDeDepart();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 3, {}), 0, zone_champ_de_bataille);
    etat.objets[ours].compteurs = {Compteur{1, 1, 2}, Compteur{-1, -1, 1}};
    Caracteristiques relues = projeterPuisRelire(etat).caracteristiques()[ours];
    verifier(relues.force == 3 && relues.endurance == 4, "2/3 avec deux +1/+1 et un -1/-1 : 3/4");
}

static void motsClesImprimes() {
    Etat etat = etatDeDepart();
    int secoureur = ajouterObjet(etat, fabriquerCreature(2, 3, {mot_cle_vol, mot_cle_vigilance}), 0, zone_champ_de_bataille);
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    Relecture relecture = projeterPuisRelire(etat);
    std::vector<int> motsCles = relecture.caracteristiques()[secoureur].motsCles;
    verifier(motsCles.size() == 2 && contient(motsCles, mot_cle_vol) && contient(motsCles, mot_cle_vigilance), "vol et vigilance");
    verifier(relecture.caracteristiques()[ours].motsCles.empty(), "sans mot-clé");
}

static void malDInvocation() {
    Etat etat = etatDeDepart();
    etat.tour = 4;
    int nouveau = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    int ancien = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    int rapide = ajouterObjet(etat, fabriquerCreature(2, 2, {mot_cle_celerite}), 0, zone_champ_de_bataille);
    int pioche = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_bibliotheque);
    etat.objets[nouveau].arriveAuTour = 4;
    etat.objets[ancien].arriveAuTour = 3;
    etat.objets[rapide].arriveAuTour = 4;
    std::vector<Caracteristiques> relues = projeterPuisRelire(etat).caracteristiques();
    verifier(relues[nouveau].malDInvocation, "arrivé ce tour : mal d'invocation");
    verifier(!relues[ancien].malDInvocation, "arrivé tour d'avant : pas de mal d'invocation");
    verifier(!relues[rapide].malDInvocation, "célérité : pas de mal d'invocation");
    verifier(!relues[pioche].malDInvocation, "bibliothèque : pas de mal d'invocation");
}

// compteur ajouté après deduire, comme par règle en cours d'enchaînement
static void recalculerApresCompteur() {
    Etat etat = etatDeDepart();
    etat.tour = 2;
    int ours = ajouterObjet(etat, fabriquerCreature(2, 3, {mot_cle_vol}), 0, zone_champ_de_bataille);
    etat.objets[ours].compteurs = {Compteur{1, 1, 1}};
    etat.objets[ours].arriveAuTour = 2;

    Journal journal;
    Hasard hasard(1);
    Relecture relecture(etat);
    chr::Shared_obj<REGLES> store = REGLES::create(journal, hasard, relecture);
    projeter(etat, *store);
    store->compteur(ours, 1, 1, 2);
    store->recalculer(ours);
    store->relire();

    Caracteristiques relues = relecture.caracteristiques()[ours];
    verifier(relues.force == 5 && relues.endurance == 6, "2/3 avec trois +1/+1 : 5/6, compté une fois");
    verifier(relues.motsCles.size() == 1 && relues.motsCles[0] == mot_cle_vol, "vol recalculé sans doublon");
    verifier(relues.malDInvocation, "mal d'invocation recalculé");
}

int main() {
    statsImprimees();
    statsAvecCompteurs();
    motsClesImprimes();
    malDInvocation();
    recalculerApresCompteur();
    return 0;
}
