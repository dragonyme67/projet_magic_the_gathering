#include "cartes/CapaciteLoyaute.hpp"

#include "ReglesREGLES.hh"
#include "cartes/CapaciteDeclenchee.hpp"
#include "cartes/Cout.hpp"
#include "cartes/LectureEffets.hpp"
#include "cartes/Traduction.hpp"
#include "store/Projection.hpp"

CapaciteLoyaute::CapaciteLoyaute(int cout, std::vector<Effet> effets, std::vector<ExigenceDeCible> cibles, std::string texte, int ligne)
    : cout_(cout), effets_(effets), cibles_(cibles), texte_(texte), ligne_(ligne) {}

void CapaciteLoyaute::projeter(int objet, int numero, REGLES& store) const {
    store.capacite_loyaute(objet, numero, cout_);
    projeterExigences(objet, numero, cibles_, store);
    projeterEffets(objet, numero, effets_, store);
}

int CapaciteLoyaute::cout() const {
    return cout_;
}

const std::vector<ExigenceDeCible>& CapaciteLoyaute::cibles() const {
    return cibles_;
}

const std::string& CapaciteLoyaute::texte() const {
    return texte_;
}

int CapaciteLoyaute::ligne() const {
    return ligne_;
}

// règle dans editions/kaladesh/regles/85
static const std::string emblemeDeDovin = "You get an emblem with \"Your opponents can't untap more than two permanents during their untap steps.\"";

std::shared_ptr<const CapaciteLoyaute> lireCapaciteLoyaute(const std::string& ligne, const std::string& nom, int rang) {
    const std::string moins = "\xe2\x88\x92";     // signe moins typographique
    std::string texte = commencePar(ligne, moins) ? "-" + ligne.substr(moins.size()) : ligne;
    int deuxPoints = texte.find(": ");
    if (deuxPoints <= 0) {
        return nullptr;
    }
    std::string cout = texte.substr(0, deuxPoints);
    int signe = cout[0] == '-' ? -1 : 1;
    std::string nombre = cout[0] == '-' || cout[0] == '+' ? cout.substr(1) : cout;
    if (!estUnNombre(nombre) || (cout[0] != '-' && cout[0] != '+' && nombre != "0")) {
        return nullptr;
    }
    std::vector<Effet> effets;
    std::vector<ExigenceDeCible> cibles;
    const std::string effet = texte.substr(deuxPoints + 2);
    if (lireEmbleme(effet, rang) != nullptr || effet == emblemeDeDovin) {
        effets = {Effet()};
        effets[0].genre = effet_creer_embleme;
    } else if (!lireEffets(normaliser(effet, nom), effets, cibles) || effets.empty()) {
        return nullptr;
    }
    return std::make_shared<const CapaciteLoyaute>(signe * std::stoi(nombre), effets, cibles, ligne, rang);
}
