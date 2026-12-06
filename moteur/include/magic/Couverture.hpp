#pragma once

#include <string>
#include <vector>

#include "magic/Carte.hpp"

namespace magic {

// Ce que le moteur sait faire d'une carte
enum class Couverture {
    Implementee,     // jouable, et tout ce qu'elle dit est géré
    Partielle,       // un permanent jouable dont au moins une ligne n'est pas gérée
    NonImplementee,  // un sort dont l'effet n'est pas géré : il se résout à vide
};

struct RapportCarte {
    Couverture couverture = Couverture::Implementee;
    std::vector<std::string> manques;  // les lignes du texte qui ne sont pas gérées
};

// Écrit à la main (Registre), lu dans le texte (capacités, effets simples) ou ignoré
RapportCarte evaluerCarte(const Carte& carte);

}
