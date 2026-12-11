#include "etat/Etat.hpp"

std::vector<int> Etat::dans(int joueur, int zone) const {
    std::vector<int> ids;
    for (const Objet& objet : objets) {
        if (objet.controleur == joueur && objet.zone == zone) {
            ids.push_back(objet.id);
        }
    }
    // tri par insertion
    for (int i = 1; i < ids.size(); i++) {
        for (int j = i; j > 0 && objets[ids[j - 1]].position > objets[ids[j]].position; j--) {
            int echange = ids[j - 1];
            ids[j - 1] = ids[j];
            ids[j] = echange;
        }
    }
    return ids;
}
