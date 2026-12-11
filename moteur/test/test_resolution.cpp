#include "actions/LancerSort.hpp"
#include "actions/PasserPriorite.hpp"
#include "codes/Etapes.hpp"
#include "codes/Evenements.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

// etatDeDepart : tour 1, joueur 0 actif, phase principale 1, priorité au joueur 0

static void passerDeuxFois(Partie& partie) {
    partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
    partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
}

// objet mis sur pile par joueur, au sommet
static void empiler(Etat& etat, int objet, int joueur) {
    etat.objets[objet].zone = zone_pile;
    int position = etat.pile.size();
    etat.pile.push_back(ElementPile{position, element_sort, objet, joueur, -1, 0, 0});
}

static void creatureLanceeArriveEnJeu() {
    Etat etat = etatDeDepart();
    etat.tour = 3;
    Carte carte = *fabriquerCreature(2, 2, {});
    carte.cout = lireCout("{G}");
    int ours = ajouterObjet(etat, std::make_shared<const Carte>(carte), 0, zone_main);
    etat.joueurs[0].mana[couleur_vert] = 1;
    Partie partie(etat);
    verifier(partie.appliquer(0, LancerSort(ours, 0, 0)).accepte, "créature lancée");
    passerDeuxFois(partie);
    const Etat& apres = partie.etat();
    verifier(apres.objets[ours].zone == zone_champ_de_bataille && apres.objets[ours].controleur == 0, "créature en jeu chez Alice");
    verifier(apres.objets[ours].arriveAuTour == 3, "arrivée au tour 3");
    verifier(projeterPuisRelire(apres).caracteristiques()[ours].malDInvocation, "mal d'invocation");
    verifier(apres.pile.empty(), "pile vide");
    verifier(apres.etape == etape_principale_1, "même étape");
    verifier(apres.joueurAttendu == 0 && apres.passesDePriorite == 0, "priorité au joueur actif, passes à 0");
    const std::vector<Evenement>& evenements = partie.journal().evenements;
    const Evenement& resolution = evenements.back();
    verifier(resolution.code == evenement_resolution && resolution.a == ours,
             "résolution notée au journal");
    verifier(evenements[resolution.cause].code == evenement_passe && evenements[resolution.cause].a == 1, "causée par seconde passe");
}

static void ephemereEtRituelAuCimetiere() {
    Etat etat = etatDeDepart();
    int ephemere = ajouterObjet(etat, fabriquerCarte({type_ephemere}, ""), 1, zone_main);
    int rituel = ajouterObjet(etat, fabriquerCarte({type_rituel}, ""), 0, zone_main);
    empiler(etat, rituel, 0);
    empiler(etat, ephemere, 1);
    Partie partie(etat);
    passerDeuxFois(partie);
    verifier(partie.etat().objets[ephemere].zone == zone_cimetiere && partie.etat().objets[ephemere].controleur == 1,
             "sommet résolu d'abord : éphémère au cimetière de Bob");
    verifier(partie.etat().objets[rituel].zone == zone_pile && partie.etat().pile.size() == 1, "rituel encore sur pile");
    verifier(partie.etat().joueurAttendu == 0, "priorité au joueur actif après sort de Bob");
    passerDeuxFois(partie);
    verifier(partie.etat().objets[rituel].zone == zone_cimetiere && partie.etat().pile.empty(), "rituel au cimetière, pile vide");
}

static void troisElementsDansLOrdre() {
    Etat etat = etatDeDepart();
    int premier = ajouterObjet(etat, fabriquerCarte({type_rituel}, ""), 0, zone_main);
    int deuxieme = ajouterObjet(etat, fabriquerCarte({type_ephemere}, ""), 1, zone_main);
    int troisieme = ajouterObjet(etat, fabriquerCarte({type_ephemere}, ""), 0, zone_main);
    empiler(etat, premier, 0);
    empiler(etat, deuxieme, 1);
    empiler(etat, troisieme, 0);
    Partie partie(etat);
    std::vector<int> attendus = {troisieme, deuxieme, premier};
    for (int rang = 0; rang < 3; rang++) {
        passerDeuxFois(partie);
        verifier(partie.etat().objets[attendus[rang]].zone == zone_cimetiere, "sommet résolu en " + std::to_string(rang + 1));
        verifier(partie.etat().pile.size() == 2 - rang, "pile diminue d'un");
    }
}

static void unePasseNeResoutPas() {
    Etat etat = etatDeDepart();
    int ours = ajouterObjet(etat, fabriquerCreature(2, 2, {}), 0, zone_main);
    empiler(etat, ours, 0);
    Partie partie(etat);
    partie.appliquer(0, PasserPriorite());
    verifier(partie.etat().objets[ours].zone == zone_pile && partie.etat().joueurAttendu == 1, "une passe : Bob reçoit priorité");
}

static void pileVideChangeDEtape() {
    Partie partie(etatDeDepart());
    passerDeuxFois(partie);
    verifier(partie.etat().etape == etape_debut_combat, "pile vide : étape suivante");
}

int main() {
    creatureLanceeArriveEnJeu();
    ephemereEtRituelAuCimetiere();
    troisElementsDansLOrdre();
    unePasseNeResoutPas();
    pileVideChangeDEtape();
    return 0;
}
