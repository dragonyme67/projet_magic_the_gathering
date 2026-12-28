// parties préparées pour les tests de cartes : Alice (0) joue, tour 3
#pragma once

#include "actions/Choisir.hpp"
#include "actions/DeclarerAttaquants.hpp"
#include "actions/DeclarerBloqueurs.hpp"
#include "actions/LancerSort.hpp"
#include "actions/PasserPriorite.hpp"
#include "codes/Couleurs.hpp"
#include "codes/Decisions.hpp"
#include "codes/Etapes.hpp"
#include "codes/GenresDeChoix.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "test/Test.hpp"

// mana de chaque couleur, une carte à piocher
inline Etat depart() {
    Etat etat = etatDeDepart();
    etat.tour = 3;
    etat.etape = etape_principale_1;
    for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) etat.joueurs[0].mana[couleur] = 5;
    ajouterObjet(etat, fabriquerTerrain(), 0, zone_bibliotheque);
    return etat;
}

// Alice déclare ses attaquants, avec cette énergie
inline Etat departAttaque(int energie) {
    Etat etat = depart();
    etat.etape = etape_attaquants;
    etat.decisionAttendue = decision_attaquants;
    etat.joueurs[0].energie = energie;
    return etat;
}

// en jeu, sans mal d'invocation
inline int ajouterEnJeu(Etat& etat, std::shared_ptr<const Carte> carte, int joueur = 0) {
    int objet = ajouterObjet(etat, carte, joueur, zone_champ_de_bataille);
    etat.objets[objet].arriveAuTour = 1;
    return objet;
}

inline int ajouterAttaquant(Etat& etat, std::shared_ptr<const Carte> carte) {
    return ajouterEnJeu(etat, carte);
}

// passe, n'attaque pas ou ne bloque pas, selon ce qui est attendu
inline void neRienFaire(Partie& partie) {
    const int joueur = partie.etat().joueurAttendu;
    const int decision = partie.etat().decisionAttendue;
    if (decision == decision_attaquants) {
        partie.appliquer(joueur, DeclarerAttaquants({}));
    } else if (decision == decision_bloqueurs) {
        partie.appliquer(joueur, DeclarerBloqueurs({}));
    } else {
        partie.appliquer(joueur, PasserPriorite());
    }
}

// les deux joueurs passent jusqu'à pile vide ; déclencheurs compris ; s'arrête à une question
inline void toutResoudre(Partie& partie) {
    for (int passe = 0; passe < 10 && !partie.etat().pile.empty(); passe++) {
        partie.appliquer(partie.etat().joueurAttendu, PasserPriorite());
    }
}

inline Resultat lancer(Partie& partie, int sort, const std::vector<Cible>& cibles = {}) {
    return partie.appliquer(0, LancerSort(sort, 0, 0, {}, cibles));
}

// réponse à la question posée, puis la suite jusqu'à la prochaine question
inline void repondre(Partie& partie, const std::vector<int>& reponses, const std::string& message) {
    verifier(partie.etat().decisionAttendue == decision_choix, message + " : question posée");
    verifier(partie.appliquer(partie.etat().choix.joueur, Choisir(reponses)).accepte, message + " : réponse acceptée");
    toutResoudre(partie);
}

inline bool questionPosee(const Partie& partie) {
    return partie.etat().decisionAttendue == decision_choix && partie.etat().choix.genre == choix_oui_non;
}
