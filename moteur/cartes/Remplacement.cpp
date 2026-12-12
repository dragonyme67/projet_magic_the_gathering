#include "cartes/Remplacement.hpp"

#include "ReglesREGLES.hh"
#include "codes/Remplacements.hpp"

Remplacement::Remplacement(int genre, int sauf) : genre_(genre), sauf_(sauf) {}

void Remplacement::projeter(int objet, int, REGLES& store) const {
    store.remplacement(objet, genre_, sauf_);
}

std::shared_ptr<const Remplacement> lireRemplacement(const std::string& ligne) {
    if (ligne == "this enters tapped.") {
        return std::make_shared<const Remplacement>(remplacement_arrive_engage, sauf_rien);
    }
    if (ligne == "this enters tapped unless you control two or fewer other lands.") {
        return std::make_shared<const Remplacement>(remplacement_arrive_engage, sauf_peu_de_terrains);
    }
    return nullptr;
}
