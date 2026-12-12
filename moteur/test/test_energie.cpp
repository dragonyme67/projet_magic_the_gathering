#include "actions/ActiverCapacite.hpp"
#include "actions/PasserPriorite.hpp"
#include "cartes/CapaciteActivee.hpp"
#include "cartes/LectureCapacites.hpp"
#include "codes/Etapes.hpp"
#include "codes/Refus.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static std::shared_ptr<const Carte> creature(const std::string& texte) {
    Carte carte;
    carte.types = {type_creature};
    carte.force = 2;
    carte.endurance = 2;
    lireTexte(carte, texte);
    verifier(carte.lignesNonLues.empty(), "lu : " + texte);
    return std::make_shared<const Carte>(carte);
}

// « Pay {E}{E} », « Pay eight {E} »
static void lecture() {
    std::shared_ptr<const CapaciteActivee> deux = lireCapaciteActivee("Pay {E}{E}: Put a +1/+1 counter on this creature.", "Cub", 0);
    verifier(deux != nullptr && deux->energie() == 2 && deux->cout().generique == 0, "deux énergie");
    std::shared_ptr<const CapaciteActivee> huit = lireCapaciteActivee("{T}, Pay eight {E}: This creature deals 6 damage to target creature.", "Torch", 0);
    verifier(huit != nullptr && huit->energie() == 8, "huit énergie");
}

// 107.14 : énergie retirée en payant ; refus avec le manque, état inchangé
static void payer() {
    Etat etat = etatDeDepart();
    etat.etape = etape_principale_1;
    etat.joueurs[0].energie = 3;
    int ourson = ajouterObjet(etat, creature("Pay {E}{E}: Put a +1/+1 counter on this creature."), 0, zone_champ_de_bataille);
    Partie partie(etat);
    verifier(partie.appliquer(0, ActiverCapacite(ourson, 0)).accepte && partie.etat().joueurs[0].energie == 1, "2 énergie payées");
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(projeterPuisRelire(partie.etat()).caracteristiques()[ourson].force == 3, "marqueur posé");
    Resultat manque = partie.essayer(0, ActiverCapacite(ourson, 0));
    verifier(!manque.accepte && manque.refus == refus_energie_manquante && manque.valeurDuRefus == 1, "refus : il manque 1 énergie");
    verifier(partie.etat().joueurs[0].energie == 1, "rien payé");
}

int main() {
    lecture();
    payer();
    return 0;
}
