#include "magic/Jetons.hpp"

#include <map>

namespace magic {

using Illustrations = std::vector<std::shared_ptr<const Carte>>;

static std::map<std::string, Illustrations>& cartesDeJetons() {
    static std::map<std::string, Illustrations> cartes;
    return cartes;
}

void Jetons::enregistrer(const Carte& carte) {
    cartesDeJetons()[carte.nom].push_back(std::make_shared<const Carte>(carte));
}

void Jetons::enregistrer(const std::vector<Carte>& cartes) {
    for (const Carte& carte : cartes) enregistrer(carte);
}

void Jetons::vider() {
    cartesDeJetons().clear();
}

const Illustrations& Jetons::illustrations(const std::string& nom) {
    static const Illustrations aucune;
    auto it = cartesDeJetons().find(nom);
    return it == cartesDeJetons().end() ? aucune : it->second;
}

}
