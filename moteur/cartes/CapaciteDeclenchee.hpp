#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cartes/Capacite.hpp"
#include "cartes/Effet.hpp"
#include "cartes/ExigenceDeCible.hpp"

// « When this creature enters, … » ; genre et quoi : codes/Declencheurs.hpp ; au plus une cible
class CapaciteDeclenchee : public Capacite {
public:
    CapaciteDeclenchee(int genre, int quoi, std::vector<Effet> effets, std::vector<ExigenceDeCible> cibles, std::string texte, int ligne);
    void projeter(int objet, int numero, REGLES& store) const override;
    const std::string& texte() const;
    int ligne() const;
private:
    int genre_;
    int quoi_;
    std::vector<Effet> effets_;
    std::vector<ExigenceDeCible> cibles_;
    std::string texte_;
    int ligne_;
};

// nullptr si la condition ou les effets ne sont pas lus
std::shared_ptr<const CapaciteDeclenchee> lireCapaciteDeclenchee(const std::string& ligne, const std::string& nom, int rang);

// 702.123a : « Fabricate 2 », capacité déclenchée d'arrivée ; nullptr sinon
std::shared_ptr<const CapaciteDeclenchee> lireFabrication(const std::string& ligne, int rang);
