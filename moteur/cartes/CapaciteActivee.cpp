#include "cartes/CapaciteActivee.hpp"

#include "ReglesREGLES.hh"
#include "cartes/LectureEffets.hpp"
#include "cartes/Traduction.hpp"
#include "store/Projection.hpp"

CapaciteActivee::CapaciteActivee(Cout cout, bool engager, bool sacrifier, bool commeUnRituel, std::vector<Effet> effets,
                                 std::vector<ExigenceDeCible> cibles, std::string texte, int ligne)
    : cout_(cout), engager_(engager), sacrifier_(sacrifier), commeUnRituel_(commeUnRituel), effets_(effets), cibles_(cibles), texte_(texte),
      ligne_(ligne) {}

void CapaciteActivee::projeter(int objet, int numero, REGLES& store) const {
    store.capacite_activee(objet, numero, engager_ ? 1 : 0, sacrifier_ ? 1 : 0, commeUnRituel_ ? 1 : 0);
    for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) {
        if (cout_.couleurs[couleur] > 0) store.cout_capacite(objet, numero, couleur, cout_.couleurs[couleur]);
    }
    store.cout_generique_capacite(objet, numero, cout_.generique);
    projeterExigences(objet, numero, cibles_, store);
    projeterEffets(objet, numero, effets_, store);
}

const Cout& CapaciteActivee::cout() const {
    return cout_;
}

const std::vector<ExigenceDeCible>& CapaciteActivee::cibles() const {
    return cibles_;
}

const std::string& CapaciteActivee::texte() const {
    return texte_;
}

int CapaciteActivee::ligne() const {
    return ligne_;
}

// « {2}{G} » seul : symboles de mana, sans {X} ni {E}
static bool lireMana(const std::string& morceau, Cout& cout) {
    if (morceau.empty() || morceau[0] != '{' || morceau.back() != '}' || morceau.find("{X}") != std::string::npos
        || morceau.find("{E}") != std::string::npos || morceau.find("{T}") != std::string::npos) {
        return false;
    }
    try {
        Cout lu = lireCout(morceau);
        cout.generique += lu.generique;
        for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) cout.couleurs[couleur] += lu.couleurs[couleur];
    } catch (const std::exception&) {
        return false;
    }
    return true;
}

std::shared_ptr<const CapaciteActivee> lireCapaciteActivee(const std::string& ligne, const std::string& nom, int rang) {
    int deuxPoints = ligne.find(": ");
    if (deuxPoints <= 0) {
        return nullptr;
    }
    Cout cout;
    bool engager = false;
    bool sacrifier = false;
    for (const std::string& morceau : decouper(ligne.substr(0, deuxPoints), ", ")) {
        if (morceau == "{T}") {
            engager = true;
        } else if (normaliser(morceau, nom) == "sacrifice this") {
            sacrifier = true;
        } else if (!lireMana(morceau, cout)) {
            return nullptr;
        }
    }
    std::string effet = normaliser(ligne.substr(deuxPoints + 2), nom);
    // 602.5d
    const std::string rituel = " activate only as a sorcery.";
    bool commeUnRituel = finitPar(effet, rituel);
    if (commeUnRituel) {
        effet = effet.substr(0, effet.size() - rituel.size());
    }
    std::vector<Effet> effets;
    std::vector<ExigenceDeCible> cibles;
    if (!lireEffets(effet, effets, cibles) || effets.empty()) {
        return nullptr;
    }
    return std::make_shared<const CapaciteActivee>(cout, engager, sacrifier, commeUnRituel, effets, cibles, ligne, rang);
}
