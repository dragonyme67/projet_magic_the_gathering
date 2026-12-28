#include <algorithm>

#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Zones.hpp"
#include "test/Test.hpp"

static int nombreDe(const std::vector<Compteur>& compteurs, const Compteur& cherche) {
    int nombre = 0;
    for (const Compteur& compteur : compteurs) {
        if (compteur.force == cherche.force && compteur.endurance == cherche.endurance && compteur.nombre == cherche.nombre) {
            nombre++;
        }
    }
    return nombre;
}

static bool memesCompteurs(const std::vector<Compteur>& attendus, const std::vector<Compteur>& relus) {
    if (attendus.size() != relus.size()) {
        return false;
    }
    for (const Compteur& compteur : attendus) {
        if (nombreDe(attendus, compteur) != nombreDe(relus, compteur)) {
            return false;
        }
    }
    return true;
}

static bool memesEntiers(std::vector<int> a, std::vector<int> b) {
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    return a == b;
}

static void verifierObjet(const Objet& attendu, const Objet& relu) {
    std::string objet = "objet " + std::to_string(attendu.id) + " : ";
    verifier(relu.id == attendu.id && relu.carte == attendu.carte, objet + "id et carte");
    verifier(relu.proprietaire == attendu.proprietaire, objet + "propriétaire");
    verifier(relu.controleur == attendu.controleur, objet + "contrôleur");
    verifier(relu.zone == attendu.zone, objet + "zone");
    verifier(relu.position == attendu.position, objet + "position");
    verifier(relu.engage == attendu.engage, objet + "engagé");
    verifier(relu.arriveAuTour == attendu.arriveAuTour, objet + "arrivé au tour");
    verifier(relu.degatsMarques == attendu.degatsMarques, objet + "dégâts marqués");
    verifier(relu.blesseParContactMortel == attendu.blesseParContactMortel, objet + "blessé par contact mortel");
    verifier(memesCompteurs(attendu.compteurs, relu.compteurs), objet + "compteurs");
    verifier(relu.jeton == attendu.jeton && relu.carte == attendu.carte, objet + "jeton");
    verifier(relu.attacheA == attendu.attacheA, objet + "attaché à");
    verifier(relu.exileePar == attendu.exileePar && relu.lienDExil == attendu.lienDExil, objet + "exilé par");
    verifier(relu.jouablePar == attendu.jouablePar && relu.dureeJouable == attendu.dureeJouable && relu.payeeAvecToutMana == attendu.payeeAvecToutMana
                 && relu.exileeApresResolution == attendu.exileeApresResolution,
             objet + "jouable hors de la main");
    verifier(relu.loyaute == attendu.loyaute && relu.loyauteActiveeAuTour == attendu.loyauteActiveeAuTour, objet + "loyauté");
}

static void verifierMemeEtat(const Etat& attendu, const Etat& relu) {
    verifier(relu.tour == attendu.tour, "tour");
    verifier(relu.joueurActif == attendu.joueurActif, "joueur actif");
    verifier(relu.etape == attendu.etape, "étape");
    verifier(relu.joueurAttendu == attendu.joueurAttendu && relu.decisionAttendue == attendu.decisionAttendue, "attente");
    verifier(relu.passesDePriorite == attendu.passesDePriorite, "passes");
    verifier(relu.partieTerminee == attendu.partieTerminee && relu.vainqueur == attendu.vainqueur, "fin de partie");
    verifier(relu.joueurs.size() == attendu.joueurs.size(), "nombre de joueurs");
    for (int joueur = 0; joueur < attendu.joueurs.size(); joueur++) {
        verifier(relu.joueurs[joueur].nom == attendu.joueurs[joueur].nom, "nom du joueur " + std::to_string(joueur));
        verifier(relu.joueurs[joueur].vie == attendu.joueurs[joueur].vie, "vie du joueur " + std::to_string(joueur));
        verifier(relu.joueurs[joueur].aPiocheDansUneBibliothequeVide == attendu.joueurs[joueur].aPiocheDansUneBibliothequeVide,
                 "pioche dans le vide du joueur " + std::to_string(joueur));
        verifier(relu.joueurs[joueur].terrainsJoues == attendu.joueurs[joueur].terrainsJoues, "terrains joués du joueur " + std::to_string(joueur));
        verifier(relu.joueurs[joueur].sortsLances == attendu.joueurs[joueur].sortsLances && relu.joueurs[joueur].marqueurPose == attendu.joueurs[joueur].marqueurPose,
                 "ce tour du joueur " + std::to_string(joueur));
        verifier(relu.joueurs[joueur].aPerdu == attendu.joueurs[joueur].aPerdu, "défaite du joueur " + std::to_string(joueur));
        verifier(relu.joueurs[joueur].mana == attendu.joueurs[joueur].mana, "réserve du joueur " + std::to_string(joueur));
        verifier(relu.joueurs[joueur].energie == attendu.joueurs[joueur].energie, "énergie du joueur " + std::to_string(joueur));
    }
    verifier(relu.pile.size() == attendu.pile.size(), "taille de pile");
    for (int position = 0; position < attendu.pile.size(); position++) {
        const ElementPile& a = attendu.pile[position];
        const ElementPile& r = relu.pile[position];
        verifier(r.id == a.id && r.genre == a.genre && r.source == a.source && r.controleur == a.controleur && r.capacite == a.capacite
                     && r.x == a.x && r.mode == a.mode,
                 "élément de pile " + std::to_string(position));
        verifier(r.retenus.size() == a.retenus.size() && r.nombreRetenu == a.nombreRetenu, "retenus de l'élément " + std::to_string(position));
        for (int rang = 0; rang < a.retenus.size(); rang++) {
            verifier(r.retenus[rang].objet == a.retenus[rang].objet && r.retenus[rang].role == a.retenus[rang].role, "retenu " + std::to_string(rang));
        }
        verifier(r.cibles.size() == a.cibles.size(), "nombre de cibles de l'élément " + std::to_string(position));
        for (int rang = 0; rang < a.cibles.size(); rang++) {
            verifier(r.cibles[rang].joueur == a.cibles[rang].joueur && r.cibles[rang].id == a.cibles[rang].id, "cible " + std::to_string(rang));
        }
    }
    verifier(relu.effets.size() == attendu.effets.size(), "nombre d'effets continus");
    for (int rang = 0; rang < attendu.effets.size(); rang++) {
        const EffetContinu& a = attendu.effets[rang];
        const EffetContinu& r = relu.effets[rang];
        verifier(r.genre == a.genre && r.objet == a.objet && r.force == a.force && r.endurance == a.endurance && r.motCle == a.motCle
                     && r.duree == a.duree && r.source == a.source && r.type == a.type && r.joueur == a.joueur,
                 "effet continu " + std::to_string(rang));
    }
    verifier(relu.declencheurs.size() == attendu.declencheurs.size(), "nombre de déclencheurs en attente");
    for (const DeclencheurEnAttente& d : attendu.declencheurs) {
        bool trouve = false;
        for (const DeclencheurEnAttente& r : relu.declencheurs) {
            trouve = trouve || (r.source == d.source && r.capacite == d.capacite && r.controleur == d.controleur && r.cause == d.cause);
        }
        verifier(trouve, "déclencheur en attente de " + std::to_string(d.source));
    }
    const ChoixEnAttente& c = attendu.choix;
    const ChoixEnAttente& rc = relu.choix;
    verifier(rc.joueur == c.joueur && rc.genre == c.genre && rc.source == c.source && rc.capacite == c.capacite && rc.min == c.min && rc.max == c.max
                 && rc.options == c.options && rc.element == c.element && rc.rangDEffet == c.rangDEffet,
             "choix en attente");
    verifier(relu.combat.size() == attendu.combat.size(), "nombre d'attaquants");
    for (const Attaque& attaque : attendu.combat) {
        bool trouve = false;
        for (const Attaque& lue : relu.combat) {
            trouve = trouve || (lue.attaquant == attaque.attaquant && lue.joueur == attaque.joueur
                                && memesEntiers(lue.bloqueurs, attaque.bloqueurs) && lue.repartition == attaque.repartition
                                && lue.planeswalker == attaque.planeswalker);
        }
        verifier(trouve, "attaque de l'objet " + std::to_string(attaque.attaquant));
    }
    verifier(relu.objets.size() == attendu.objets.size(), "nombre d'objets");
    for (int id = 0; id < attendu.objets.size(); id++) {
        verifierObjet(attendu.objets[id], relu.objets[id]);
    }
}

static Etat etatComplet() {
    Etat etat = etatDeDepart();
    etat.tour = 6;
    etat.joueurActif = 1;
    etat.etape = etape_bloqueurs;
    etat.joueurAttendu = 1;
    etat.decisionAttendue = decision_attaquants;
    etat.passesDePriorite = 1;
    etat.partieTerminee = true;
    etat.vainqueur = 1;
    etat.joueurs[0].aPerdu = true;
    etat.joueurs[1].aPiocheDansUneBibliothequeVide = true;
    etat.joueurs[0].terrainsJoues = 1;
    etat.joueurs[0].vie = 17;
    etat.joueurs[1].vie = 12;
    etat.joueurs[1].energie = 3;
    etat.joueurs[0].mana = {1, 0, 2, 0, 3, 0};
    etat.joueurs[1].mana = {0, 4, 0, 5, 0, 6};

    int volant = ajouterObjet(etat, fabriquerCreature(2, 3, {mot_cle_vol}), 1, zone_champ_de_bataille);
    Objet& premier = etat.objets[volant];
    premier.controleur = 0;
    premier.position = 3;
    premier.engage = true;
    premier.arriveAuTour = 5;
    premier.degatsMarques = 2;
    premier.blesseParContactMortel = true;
    premier.compteurs = {Compteur{1, 1, 2}, Compteur{-1, -1, 1}};

    int exilee = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 1, zone_exil);
    etat.objets[exilee].exileePar = volant;
    etat.objets[exilee].lienDExil = lien_exilee_avec;
    etat.objets[exilee].jouablePar = 0;
    etat.objets[exilee].dureeJouable = duree_permanente;
    etat.objets[exilee].payeeAvecToutMana = true;
    etat.objets[exilee].exileeApresResolution = true;
    etat.joueurs[0].sortsLances = 2;
    etat.joueurs[1].marqueurPose = true;

    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_cimetiere);
    Objet& second = etat.objets[ours];
    second.controleur = 1;
    second.position = 4;
    second.engage = true;
    second.arriveAuTour = 2;
    second.degatsMarques = 7;
    second.compteurs = {Compteur{0, 2, 3}};

    etat.combat = {Attaque{volant, 1, {ours, 7}, {{ours, 1}, {7, 2}}}, Attaque{ours, 0, {}, {}, volant}};
    etat.effets = {EffetContinu{effet_bonus, ours, 2, -1, -1, duree_fin_du_tour, volant},
                   EffetContinu{effet_donner_mot_cle, volant, 0, 0, mot_cle_vol, duree_permanente, ours},
                   EffetContinu{effet_devenir_creature, volant, 0, 0, -1, duree_fin_du_tour, volant},
                   EffetContinu{effet_prevenir_combat, -1, 0, 0, -1, duree_fin_du_tour, ours},
                   EffetContinu{effet_prendre_controle, volant, 0, 0, -1, duree_fin_du_tour, 0, type_creature, 1}};
    etat.jetons = {fabriquerCreature(1, 1, {mot_cle_vol})};
    int thopter = ajouterObjet(etat, etat.jetons[0], 0, zone_champ_de_bataille);
    etat.objets[thopter].jeton = 0;
    etat.objets[volant].attacheA = ours;
    etat.objets[volant].loyaute = 4;
    etat.objets[volant].loyauteActiveeAuTour = 2;
    etat.declencheurs = {DeclencheurEnAttente{volant, 2, 1, ours}, DeclencheurEnAttente{ours, 0, 0}};
    etat.choix = ChoixEnAttente{1, choix_defausse, volant, -1, 2, 2, {ours, volant, 7}, 1, 3};
    etat.pile = {ElementPile{0, element_sort, ours, 1, -1, 0, 0}, ElementPile{1, element_sort, volant, 0, 2, 3, 1, {Cible{true, 1}, Cible{false, ours}}}};
    etat.pile[1].retenus = {Retenu{ours, role_choisie}};
    etat.pile[1].nombreRetenu = 4;
    return etat;
}

static void etatCompletRevientIdentique() {
    Etat depart = etatComplet();
    Relecture relecture = projeterPuisRelire(depart);
    verifier(!relecture.aRefuse(), "aucun refus");
    verifierMemeEtat(depart, relecture.etat());
}

static void etatParDefautRevientIdentique() {
    Etat depart = etatDeDepart();
    ajouterObjet(depart, fabriquerCreature(1, 1, {}), 0, zone_bibliotheque);
    verifierMemeEtat(depart, projeterPuisRelire(depart).etat());
}

static void ordreDeMainGarde() {
    Etat depart = etatDeDepart();
    int premiere = ajouterObjet(depart, fabriquerCreature(1, 1, {}), 1, zone_main);
    int deuxieme = ajouterObjet(depart, fabriquerCreature(1, 1, {}), 1, zone_main);
    int troisieme = ajouterObjet(depart, fabriquerCreature(1, 1, {}), 1, zone_main);
    depart.objets[premiere].position = 2;
    depart.objets[troisieme].position = 0;
    std::vector<int> attendu = {troisieme, deuxieme, premiere};
    verifier(depart.dans(1, zone_main) == attendu, "dans : main triée par position");
    verifier(projeterPuisRelire(depart).etat().dans(1, zone_main) == attendu, "ordre de main gardé à l'aller-retour");
}

int main() {
    etatCompletRevientIdentique();
    etatParDefautRevientIdentique();
    ordreDeMainGarde();
    return 0;
}
