#include "partie/MiseEnPlace.hpp"

Etat miseEnPlace(const std::vector<Deck>& decks, Hasard& hasard) {
    Etat etat;
    for (int joueur = 0; joueur < decks.size(); joueur++) {
        etat.joueurs.push_back(Joueur{decks[joueur].joueur});
        ajouterBibliotheque(etat, joueur, decks[joueur], hasard);
    }
    return etat;
}



void ajouterBibliotheque(Etat& etat, int joueur, const Deck& deck, Hasard& hasard) {
    std::vector<int> ids;
    for (const std::shared_ptr<const Carte>& carte : deck.cartes) {
        Objet objet;
        objet.id = etat.objets.size();
        objet.carte = carte;
        objet.proprietaire = joueur;
        objet.controleur = joueur;
        objet.zone = zone_bibliotheque;
        etat.objets.push_back(objet);
        ids.push_back(objet.id);
    }
    hasard.melanger(ids);
    for (int position = 0; position < ids.size(); position++) {
        etat.objets[ids[position]].position = position;
    }
}
