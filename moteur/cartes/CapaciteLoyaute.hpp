#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cartes/Capacite.hpp"
#include "cartes/Effet.hpp"
#include "cartes/ExigenceDeCible.hpp"

// 606 : « +1: … », « −3: … » ; cout : loyauté ajoutée (négative : retirée)
class CapaciteLoyaute : public Capacite {
public:
    CapaciteLoyaute(int cout, std::vector<Effet> effets, std::vector<ExigenceDeCible> cibles, std::string texte, int ligne);
    void projeter(int objet, int numero, REGLES& store) const override;
    int cout() const;
    const std::vector<ExigenceDeCible>& cibles() const;
    const std::string& texte() const;
    int ligne() const;
private:
    int cout_;
    std::vector<Effet> effets_;
    std::vector<ExigenceDeCible> cibles_;
    std::string texte_;
    int ligne_;
};

// nullptr si la ligne n'est pas une capacité de loyauté ou si ses effets ne sont pas lus
std::shared_ptr<const CapaciteLoyaute> lireCapaciteLoyaute(const std::string& ligne, const std::string& nom, int rang);
