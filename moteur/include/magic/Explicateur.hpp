#pragma once

#include <map>
#include <string>
#include <vector>

#include "magic/Etat.hpp"
#include "magic/Evenement.hpp"

namespace magic {

// Transforme les événements en phrases : un gabarit par règle, rempli avec les paramètres
// Gabarit : {cle} = entier ; {cle:joueur} {cle:objet} {cle:zone} {cle:phase} {cle:etape} {cle:mana} = nom lu dans l'état
class Explicateur {
public:
    static bool aUnGabarit(const std::string& regle);
    // règles décrites, pour vérifier qu'aucune règle n'en manque
    static std::vector<std::string> reglesDecrites();

    static std::string phrase(const Etat& etat, const Evenement& evenement);
    // gabarit sans paramètres (refus qui ne dépendent d'aucun objet)
    static std::string texte(const std::string& regle);
    static std::string cr(const std::string& regle);

    // identifiants de la cause initiale jusqu'à l'événement `id`
    static std::vector<int> chaine(const std::vector<Evenement>& evenements, int id);
    // les phrases de la chaîne, reliées par « → »
    static std::string explication(const std::vector<Evenement>& evenements, int id);
};

}
