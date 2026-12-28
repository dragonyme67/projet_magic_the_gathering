#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cartes/Capacite.hpp"
#include "cartes/Effet.hpp"
#include "cartes/ExigenceDeCible.hpp"
#include "codes/Zones.hpp"

struct Declencheur {
    int genre = 0;                              // codes/Declencheurs.hpp
    int quoi = 0;
};

// quand elle se déclenche : « whenever this enters or attacks » a deux déclencheurs
struct Declenchement {
    std::vector<Declencheur> declencheurs;
    int condition = condition_toujours;         // « if you control an artifact, » juste après l'événement
    int nombreDeCondition = 0;
    int zone = zone_champ_de_bataille;          // où la capacité fonctionne
};

class CapaciteDeclenchee : public Capacite {
public:
    CapaciteDeclenchee(Declenchement declenchement, std::vector<Effet> effets, std::vector<ExigenceDeCible> cibles, std::string texte, int ligne);
    void projeter(int objet, int numero, REGLES& store) const override;
    const std::string& texte() const;
    int ligne() const;
    std::shared_ptr<const CapaciteDeclenchee> depuisLaZoneDeCommandement() const;
private:
    Declenchement declenchement_;
    std::vector<Effet> effets_;
    std::vector<ExigenceDeCible> cibles_;
    std::string texte_;
    int ligne_;
};


std::shared_ptr<const CapaciteDeclenchee> lireCapaciteDeclenchee(const std::string& ligne, const std::string& nom, int rang);

std::shared_ptr<const CapaciteDeclenchee> lireFabrication(const std::string& ligne, int rang);

// « −7: You get an emblem with "Whenever …" » : capacité entre guillemets, qui fonctionne depuis la zone de commandement
std::shared_ptr<const CapaciteDeclenchee> lireEmbleme(const std::string& ligne, int rang);
