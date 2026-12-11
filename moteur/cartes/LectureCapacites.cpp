#include "cartes/LectureCapacites.hpp"

#include <map>

#include "cartes/Traduction.hpp"
#include "codes/Couleurs.hpp"
#include "codes/Types.hpp"

// 305.6 : type de terrain de base donne sa capacité, texte de rappel ignoré
static const std::map<int, int> couleursDesTerrainsDeBase = {
    {type_plaine, couleur_blanc},
    {type_ile, couleur_bleu},
    {type_marais, couleur_noir},
    {type_montagne, couleur_rouge},
    {type_foret, couleur_vert},
};

static const std::string debutMana = "{T}: Add ";

std::vector<std::string> lignes(const std::string& texte) {
    std::vector<std::string> resultat;
    std::string courante;
    for (char c : texte) {
        if (c != '\n') {
            courante += c;
        } else {
            resultat.push_back(courante);
            courante = "";
        }
    }
    resultat.push_back(courante);
    return resultat;
}

std::shared_ptr<const CapaciteMana> capaciteImplicite(int type) {
    if (couleursDesTerrainsDeBase.count(type) == 0) {
        return nullptr;
    }
    return std::make_shared<const CapaciteMana>(std::vector<int>{couleursDesTerrainsDeBase.at(type)});
}

// « {G} », « {R} or {G} », « {W}, {U}, or {B} », « one mana of any color » ; « {R}{R} » refusé
bool lireCouleurs(const std::string& produit, std::vector<int>& couleurs) {
    if (produit == "one mana of any color") {
        couleurs = {couleur_blanc, couleur_bleu, couleur_noir, couleur_rouge, couleur_vert};
        return true;
    }
    for (std::string mot : mots(produit)) {
        if (!mot.empty() && mot.back() == ',') {
            mot.pop_back();
        }
        int couleur = 0;
        if (mot == "or") {
            continue;
        }
        if (mot.size() != 3 || mot[0] != '{' || mot[2] != '}' || !codeDeLaCouleur(mot.substr(1, 1), couleur)) {
            return false;
        }
        couleurs.push_back(couleur);
    }
    return !couleurs.empty();
}

std::shared_ptr<const CapaciteMana> lireCapaciteMana(const std::string& ligne) {
    if (ligne.size() <= debutMana.size() + 1 || ligne.compare(0, debutMana.size(), debutMana) != 0 || ligne.back() != '.') {
        return nullptr;
    }
    std::string produit = ligne.substr(debutMana.size(), ligne.size() - debutMana.size() - 1);
    std::vector<int> couleurs;
    if (!lireCouleurs(produit, couleurs)) {
        return nullptr;
    }
    return std::make_shared<const CapaciteMana>(couleurs);
}

std::vector<std::shared_ptr<const Capacite>> lireCapacites(const std::string& texteOracle, const std::vector<int>& types) {
    std::vector<std::shared_ptr<const Capacite>> capacites;
    for (int type : types) {
        std::shared_ptr<const CapaciteMana> implicite = capaciteImplicite(type);
        if (implicite != nullptr) {
            capacites.push_back(implicite);
        }
    }
    for (const std::string& ligne : lignes(texteOracle)) {
        std::shared_ptr<const CapaciteMana> mana = lireCapaciteMana(ligne);
        if (mana != nullptr) {
            capacites.push_back(mana);
        }
    }
    return capacites;
}
