#include "actions/ActiverCapacite.hpp"
#include "actions/PasserPriorite.hpp"
#include "cartes/Jetons.hpp"
#include "cartes/LectureCapacites.hpp"
#include "codes/Couleurs.hpp"
#include "codes/Etapes.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

static std::shared_ptr<const Carte> permanent(const std::vector<int>& types, const std::string& texte, int force = 0, int endurance = 0) {
    Carte carte;
    carte.types = types;
    carte.force = force;
    carte.endurance = endurance;
    lireTexte(carte, texte);
    verifier(carte.lignesNonLues.empty(), "lu : " + texte);
    return std::make_shared<const Carte>(carte);
}

static Etat etatAvecMana(int quantite) {
    Etat etat = etatDeDepart();
    for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) etat.joueurs[0].mana[couleur] = quantite;
    return etat;
}

static void resoudre(Partie& partie) {
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
}

static void verifierRefus(const Etat& etat, int joueur, const ActiverCapacite& action, int refus, const std::string& message) {
    Partie partie(etat);
    Resultat resultat = partie.appliquer(joueur, action);
    verifier(!resultat.accepte && resultat.refus == refus, message + " (refus " + std::to_string(resultat.refus) + ")");
}

// Skyship Stalker : {R} payé, capacité sur la pile, bonus à la résolution
static void bonusPayeEnMana() {
    Etat etat = etatAvecMana(1);
    int stalker = ajouterObjet(etat, carteDuSet("Skyship Stalker"), 0, zone_champ_de_bataille);
    verifier(etat.objets[stalker].carte->capacites.size() == 3, "trois capacités activées");
    Partie partie(etat);
    verifier(partie.appliquer(0, ActiverCapacite(stalker, 0)).accepte, "capacité activée");
    verifier(partie.etat().pile.size() == 1 && partie.etat().pile[0].genre == element_capacite_activee && partie.etat().joueurs[0].mana[couleur_rouge] == 0,
             "sur la pile, {R} payé");
    verifier(partie.etat().joueurAttendu == 0, "117.3c : Alice garde la priorité");
    Resultat sansMana = partie.essayer(0, ActiverCapacite(stalker, 1));
    verifier(!sansMana.accepte && sansMana.refus == refus_mana_insuffisant, "refus : plus de mana");
    resoudre(partie);
    Caracteristiques c = projeterPuisRelire(partie.etat()).caracteristiques()[stalker];
    verifier(partie.etat().pile.empty() && partie.etat().objets[stalker].zone == zone_champ_de_bataille && c.force == 4, "+1/+0, source restée en jeu");
}

// Whirlermaker : {4}, {T} ; deux fois de suite impossible
static void engagerEtCreerUnJeton() {
    Etat etat = etatAvecMana(1);
    etat.jetons = lireJetons("data/database.sqlite");
    int fabrique = ajouterObjet(etat, carteDuSet("Whirlermaker"), 0, zone_champ_de_bataille);
    Partie partie(etat);
    verifier(partie.appliquer(0, ActiverCapacite(fabrique, 0)).accepte && partie.etat().objets[fabrique].engage, "engagée en payant");
    Resultat deuxieme = partie.essayer(0, ActiverCapacite(fabrique, 0));
    verifier(!deuxieme.accepte && deuxieme.refus == refus_capacite_engagee, "refus : déjà engagée");
    resoudre(partie);
    verifier(partie.etat().objets.size() == etat.objets.size() + 1, "Thopter créé");
}

// capacité de Decoction Module : cible et ciblesPossibles
static void capaciteACible() {
    Etat etat = etatAvecMana(1);
    int module = ajouterObjet(etat, permanent({type_artefact}, "{4}, {T}: Return target creature you control to its owner's hand."), 0, zone_champ_de_bataille);
    int mienne = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    Partie partie(etat);
    std::vector<std::vector<Cible>> possibles = partie.ciblesPossibles(0, module, 0, 0);
    verifier(possibles.size() == 1 && possibles[0].size() == 1 && possibles[0][0].id == mienne, "seule ma créature");
    verifier(!partie.essayer(0, ActiverCapacite(module, 0)).accepte, "refus : cible manquante");
    verifier(partie.appliquer(0, ActiverCapacite(module, 0, 0, {Cible{false, mienne}})).accepte, "activée avec sa cible");
    resoudre(partie);
    verifier(partie.etat().objets[mienne].zone == zone_main, "créature revenue en main");
}

static void sacrifice() {
    Etat etat = etatAvecMana(1);
    int fiole = ajouterObjet(etat, permanent({type_artefact}, "{1}, Sacrifice this artifact: You gain 3 life."), 0, zone_champ_de_bataille);
    Partie partie(etat);
    verifier(partie.appliquer(0, ActiverCapacite(fiole, 0)).accepte && partie.etat().objets[fiole].zone == zone_cimetiere, "sacrifiée en payant");
    resoudre(partie);
    verifier(partie.etat().joueurs[0].vie == 23, "3 PV gagnés");
}

static void refus() {
    Etat etat = etatAvecMana(5);
    etat.tour = 2;
    int prisme = ajouterObjet(etat, permanent({type_creature}, "{T}: You gain 1 life.", 1, 1), 0, zone_champ_de_bataille);
    etat.objets[prisme].arriveAuTour = 2;
    verifierRefus(etat, 0, ActiverCapacite(prisme, 0), refus_capacite_mal_d_invocation, "refus : mal d'invocation");
    verifierRefus(etat, 1, ActiverCapacite(prisme, 0), refus_pas_ta_priorite, "refus : pas la priorité");
    verifierRefus(etat, 0, ActiverCapacite(prisme, 3), refus_capacite_inconnue, "refus : capacité inconnue");
    int plaine = ajouterObjet(etat, fabriquerTerrain(), 0, zone_champ_de_bataille);
    verifierRefus(etat, 0, ActiverCapacite(plaine, 0), refus_capacite_inconnue, "refus : capacité de mana");
    int enMain = ajouterObjet(etat, permanent({type_artefact}, "{1}: You gain 1 life."), 0, zone_main);
    verifierRefus(etat, 0, ActiverCapacite(enMain, 0), refus_capacite_pas_en_jeu, "refus : pas en jeu");
    // 602.5d : comme un rituel
    int rituel = ajouterObjet(etat, permanent({type_artefact}, "{1}: You gain 1 life. Activate only as a sorcery."), 0, zone_champ_de_bataille);
    Etat combat = etat;
    combat.etape = etape_debut_combat;
    verifierRefus(combat, 0, ActiverCapacite(rituel, 0), refus_sort_hors_phase, "refus : hors phase principale");
    Partie partie(etat);
    verifier(partie.appliquer(0, ActiverCapacite(rituel, 0)).accepte, "en phase principale, pile vide");
    verifier(!partie.essayer(0, ActiverCapacite(rituel, 0)).accepte, "refus : pile non vide");
}

int main() {
    bonusPayeEnMana();
    engagerEtCreerUnJeton();
    capaciteACible();
    sacrifice();
    refus();
    return 0;
}
