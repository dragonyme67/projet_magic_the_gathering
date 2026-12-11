#include "store/Projection.hpp"

#include "ReglesREGLES.hh"

void projeterPartie(const Etat& etat, REGLES& store) {
    store.tour(etat.tour);
    store.joueur_actif(etat.joueurActif);
    store.etape(etat.etape);
    store.attente(etat.joueurAttendu, etat.decisionAttendue);
    store.passes(etat.passesDePriorite);
    if (etat.partieTerminee) {
        store.partie_terminee();
    }
    if (etat.vainqueur >= 0) {
        store.vainqueur(etat.vainqueur);
    }
}

void projeterJoueur(const Etat& etat, int joueur, REGLES& store) {
    store.vie(joueur, etat.joueurs[joueur].vie);
    store.terrains_joues(joueur, etat.joueurs[joueur].terrainsJoues);
    for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) {
        store.mana(joueur, couleur, etat.joueurs[joueur].mana[couleur]);
    }
    if (etat.joueurs[joueur].aPiocheDansUneBibliothequeVide) {
        store.a_pioche_dans_le_vide(joueur);
    }
    if (etat.joueurs[joueur].aPerdu) {
        store.a_perdu(joueur);
    }
}

void projeterObjet(const Objet& objet, REGLES& store) {
    store.objet(objet.id, objet.controleur, objet.zone);
    store.proprietaire(objet.id, objet.proprietaire);
    store.position(objet.id, objet.position);
    if (objet.engage) {
        store.engage(objet.id);
    }
    if (objet.arriveAuTour > 0) {
        store.arrive_au_tour(objet.id, objet.arriveAuTour);
    }
    if (objet.degatsMarques > 0) {
        store.degats_marques(objet.id, objet.degatsMarques);
    }
    if (objet.blesseParContactMortel) {
        store.blesse_par_contact_mortel(objet.id);
    }
    for (const Compteur& compteur : objet.compteurs) {
        store.compteur(objet.id, compteur.force, compteur.endurance, compteur.nombre);
    }
}

void projeterCarte(const Objet& objet, REGLES& store) {
    const Carte& carte = *objet.carte;
    for (int type : carte.types) {
        store.type(objet.id, type);
    }
    store.stats_imprimees(objet.id, carte.force, carte.endurance);
    for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) {
        if (carte.cout.couleurs[couleur] > 0) {
            store.cout(objet.id, couleur, carte.cout.couleurs[couleur]);
        }
    }
    store.cout_generique(objet.id, carte.cout.generique);
    store.cout_x(objet.id, carte.cout.x);
    for (int motCle : carte.motsCles) {
        store.mot_cle_imprime(objet.id, motCle);
    }
    for (int numero = 0; numero < carte.capacites.size(); numero++) {
        carte.capacites[numero]->projeter(objet.id, numero, store);
    }
}

void projeterPile(const Etat& etat, REGLES& store) {
    for (int position = 0; position < etat.pile.size(); position++) {
        const ElementPile& element = etat.pile[position];
        store.element_pile(element.id, position, element.genre, element.source, element.controleur, element.capacite, element.x, element.mode);
    }
}

void projeterCombat(const Etat& etat, REGLES& store) {
    for (const Attaque& attaque : etat.combat) {
        store.attaque(attaque.attaquant, attaque.joueur);
        for (int bloqueur : attaque.bloqueurs) {
            store.bloque(bloqueur, attaque.attaquant);
        }
        for (const std::pair<const int, int>& part : attaque.repartition) {
            store.repartition(attaque.attaquant, part.first, part.second);
        }
    }
}

void projeter(const Etat& etat, REGLES& store) {
    projeterPartie(etat, store);
    for (int joueur = 0; joueur < etat.joueurs.size(); joueur++) {
        projeterJoueur(etat, joueur, store);
    }
    for (const Objet& objet : etat.objets) {
        projeterObjet(objet, store);
        projeterCarte(objet, store);
    }
    projeterPile(etat, store);
    projeterCombat(etat, store);
    for (const Objet& objet : etat.objets) {
        store.deduire(objet.id);
    }
}
