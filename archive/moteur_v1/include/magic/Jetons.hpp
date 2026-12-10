#pragma once

#include <memory>
#include <string>
#include <vector>

#include "magic/Carte.hpp"

namespace magic {

// Cartes de jetons venues de Scryfall (set « tkld »…), avec leur image.
// Remplies au démarrage par l'appelant ; sans elles, le moteur fabrique un jeton sans image.
class Jetons {
public:
    // un jeton peut avoir plusieurs illustrations (trois Servo dans tkld) : toutes sont gardées
    static void enregistrer(const Carte& carte);
    static void enregistrer(const std::vector<Carte>& cartes);
    static void vider();
    // par nom anglais (« Servo ») ; vide si inconnu
    static const std::vector<std::shared_ptr<const Carte>>& illustrations(const std::string& nom);
};

}
