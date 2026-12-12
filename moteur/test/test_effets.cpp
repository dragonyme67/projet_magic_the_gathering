#include "actions/LancerSort.hpp"
#include "actions/PasserPriorite.hpp"
#include "codes/Couleurs.hpp"
#include "codes/Etapes.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "store/Relecture.hpp"
#include "test/Test.hpp"

// Alice a de quoi payer : 5 mana de chaque couleur
static Etat etatAvecMana() {
    Etat etat = etatDeDepart();
    etat.etape = etape_principale_1;
    for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) {
        etat.joueurs[0].mana[couleur] = 5;
    }
    return etat;
}

// lancé par Alice puis résolu ; état final
static Etat resoudre(const Etat& etat, int sort, std::vector<Cible> cibles) {
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(sort, 0, 0, {}, cibles)).accepte, "sort lancé");
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().pile.empty() && partie.etat().objets[sort].zone == zone_cimetiere, "sort résolu");
    return partie.etat();
}

static Caracteristiques caracteristiques(const Etat& etat, int objet) {
    return projeterPuisRelire(etat).caracteristiques()[objet];
}

static bool aLeMotCle(const Caracteristiques& c, int motCle) {
    for (int m : c.motsCles) {
        if (m == motCle) return true;
    }
    return false;
}

// Live Fast : pioche, perte de vie, énergie
static void piocherPerdreEnergie() {
    Etat etat = etatAvecMana();
    for (int i = 0; i < 3; i++) ajouterObjet(etat, fabriquerTerrain(), 0, zone_bibliotheque);
    int sort = ajouterObjet(etat, carteDuSet("Live Fast"), 0, zone_main);
    Etat fin = resoudre(etat, sort, {});
    verifier(fin.dans(0, zone_main).size() == 2 && fin.dans(0, zone_bibliotheque).size() == 1, "deux cartes piochées");
    verifier(fin.joueurs[0].vie == 18 && fin.joueurs[0].energie == 2, "2 PV perdus, 2 énergie");
}

// Essence Extraction : dégâts à une créature (morte aux actions d'état), gain de vie
static void degatsEtGain() {
    Etat etat = etatAvecMana();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 3, {}), 1, zone_champ_de_bataille);
    int sort = ajouterObjet(etat, carteDuSet("Essence Extraction"), 0, zone_main);
    Etat fin = resoudre(etat, sort, {Cible{false, ours}});
    verifier(fin.objets[ours].zone == zone_cimetiere && fin.joueurs[0].vie == 23, "créature morte, 3 PV gagnés");
}

static void degatsAuJoueur() {
    Etat etat = etatAvecMana();
    int sort = ajouterObjet(etat, fabriquerSort(type_ephemere, "", "This deals 3 damage to any target."), 0, zone_main);
    verifier(resoudre(etat, sort, {Cible{true, 1}}).joueurs[1].vie == 17, "3 dégâts à Bob");
}

// Fragmentize ; indestructible protège de « destroy »
static void detruire() {
    Etat etat = etatAvecMana();
    int artefact = ajouterObjet(etat, fabriquerCarte({type_artefact}, "{2}"), 1, zone_champ_de_bataille);
    int sort = ajouterObjet(etat, carteDuSet("Fragmentize"), 0, zone_main);
    verifier(resoudre(etat, sort, {Cible{false, artefact}}).objets[artefact].zone == zone_cimetiere, "artefact détruit");

    Etat autre = etatAvecMana();
    int dur = ajouterObjet(autre, fabriquerCreature(2, 2, {mot_cle_indestructible}), 1, zone_champ_de_bataille);
    int detruire = ajouterObjet(autre, fabriquerSort(type_ephemere, "", "Destroy target creature."), 0, zone_main);
    verifier(resoudre(autre, detruire, {Cible{false, dur}}).objets[dur].zone == zone_champ_de_bataille, "indestructible reste");
}

static void exilerEtRenvoyer() {
    Etat etat = etatAvecMana();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    int exil = ajouterObjet(etat, fabriquerSort(type_ephemere, "", "Exile target creature."), 0, zone_main);
    verifier(resoudre(etat, exil, {Cible{false, ours}}).objets[ours].zone == zone_exil, "créature exilée");

    // Aether Tradewinds : deux cibles, chacune chez son propriétaire
    Etat autre = etatAvecMana();
    int mien = ajouterObjet(autre, fabriquerCreature(1, 1, {}), 0, zone_champ_de_bataille);
    int sien = ajouterObjet(autre, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    int sort = ajouterObjet(autre, carteDuSet("Aether Tradewinds"), 0, zone_main);
    Etat fin = resoudre(autre, sort, {Cible{false, mien}, Cible{false, sien}});
    verifier(fin.objets[mien].zone == zone_main && fin.objets[sien].zone == zone_main && fin.objets[sien].controleur == 1,
             "deux permanents renvoyés chez leur propriétaire");
}

// 608.2b : une cible illégale sur deux, l'autre est quand même renvoyée
static void uneCibleSurDeux() {
    Etat etat = etatAvecMana();
    int mien = ajouterObjet(etat, fabriquerCreature(1, 1, {}), 0, zone_champ_de_bataille);
    int sien = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    int sort = ajouterObjet(etat, carteDuSet("Aether Tradewinds"), 0, zone_main);
    Partie partie(etat);
    partie.appliquer(0, LancerSort(sort, 0, 0, {}, {Cible{false, mien}, Cible{false, sien}}));
    Etat suite = partie.etat();
    suite.objets[sien].zone = zone_cimetiere;
    Partie apres(suite);
    apres.appliquer(0, PasserPriorite());
    apres.appliquer(1, PasserPriorite());
    verifier(apres.etat().objets[mien].zone == zone_main && apres.etat().objets[sien].zone == zone_cimetiere, "seule la cible légale renvoyée");
}

// Pressure Point : engager ; Ornamental Courage : dégager et bonus
static void engagerDegager() {
    Etat etat = etatAvecMana();
    for (int i = 0; i < 2; i++) ajouterObjet(etat, fabriquerTerrain(), 0, zone_bibliotheque);
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_champ_de_bataille);
    int sort = ajouterObjet(etat, carteDuSet("Pressure Point"), 0, zone_main);
    Etat fin = resoudre(etat, sort, {Cible{false, ours}});
    verifier(fin.objets[ours].engage && fin.dans(0, zone_main).size() == 1, "engagée, une carte piochée");

    int courage = ajouterObjet(fin, carteDuSet("Ornamental Courage"), 0, zone_main);
    Etat apres = resoudre(fin, courage, {Cible{false, ours}});
    Caracteristiques c = caracteristiques(apres, ours);
    verifier(!apres.objets[ours].engage && c.force == 3 && c.endurance == 5, "dégagée, +1/+3");
}

// Rush of Vitality : bonus et mots-clés jusqu'au nettoyage
static void bonusJusquAuNettoyage() {
    Etat etat = etatAvecMana();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    int sort = ajouterObjet(etat, carteDuSet("Rush of Vitality"), 0, zone_main);
    Etat fin = resoudre(etat, sort, {Cible{false, ours}});
    Caracteristiques c = caracteristiques(fin, ours);
    verifier(c.force == 3 && c.endurance == 2 && aLeMotCle(c, mot_cle_lien_de_vie) && aLeMotCle(c, mot_cle_indestructible), "+1/+0, lien de vie, indestructible");
    verifier(fin.effets.size() == 3, "trois effets continus gardés");

    fin.etape = etape_fin;
    fin.joueurAttendu = 0;
    Partie partie(fin);
    partie.appliquer(0, PasserPriorite());
    partie.appliquer(1, PasserPriorite());
    verifier(partie.etat().effets.empty() && caracteristiques(partie.etat(), ours).force == 2, "effets finis au nettoyage");
}

// Make Obsolete : seulement les créatures adverses ; endurance 0 : mort
static void creaturesAdverses() {
    Etat etat = etatAvecMana();
    int mienne = ajouterObjet(etat, fabriquerCreature(1, 1, {}), 0, zone_champ_de_bataille);
    int petite = ajouterObjet(etat, fabriquerCreature(1, 1, {}), 1, zone_champ_de_bataille);
    int grande = ajouterObjet(etat, fabriquerCreature(3, 3, {}), 1, zone_champ_de_bataille);
    int sort = ajouterObjet(etat, carteDuSet("Make Obsolete"), 0, zone_main);
    Etat fin = resoudre(etat, sort, {});
    verifier(fin.objets[mienne].zone == zone_champ_de_bataille && fin.objets[petite].zone == zone_cimetiere, "seule l'adverse 1/1 meurt");
    verifier(caracteristiques(fin, grande).force == 2, "3/3 devient 2/2");
}

static void compteurs() {
    Etat etat = etatAvecMana();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    int sort = ajouterObjet(etat, fabriquerSort(type_ephemere, "", "Put two +1/+1 counters on target creature you control."), 0, zone_main);
    Etat fin = resoudre(etat, sort, {Cible{false, ours}});
    int autre = ajouterObjet(fin, fabriquerSort(type_ephemere, "", "Put a +1/+1 counter on target creature you control."), 0, zone_main);
    Etat apres = resoudre(fin, autre, {Cible{false, ours}});
    verifier(apres.objets[ours].compteurs.size() == 1 && apres.objets[ours].compteurs[0].nombre == 3, "trois marqueurs +1/+1");
    verifier(caracteristiques(apres, ours).force == 5, "5/5");
}

// 400.7 : bonus perdu en quittant le champ de bataille
static void bonusPerduEnQuittantLeJeu() {
    Etat etat = etatAvecMana();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_champ_de_bataille);
    int charge = ajouterObjet(etat, carteDuSet("Inspired Charge"), 0, zone_main);
    Etat fin = resoudre(etat, charge, {});
    verifier(caracteristiques(fin, ours).force == 4, "+2/+1");
    int renvoi = ajouterObjet(fin, fabriquerSort(type_ephemere, "", "Return target creature to its owner's hand."), 0, zone_main);
    verifier(resoudre(fin, renvoi, {Cible{false, ours}}).effets.empty(), "bonus oublié");
}

int main() {
    piocherPerdreEnergie();
    degatsEtGain();
    degatsAuJoueur();
    detruire();
    exilerEtRenvoyer();
    uneCibleSurDeux();
    engagerDegager();
    bonusJusquAuNettoyage();
    creaturesAdverses();
    compteurs();
    bonusPerduEnQuittantLeJeu();
    return 0;
}
