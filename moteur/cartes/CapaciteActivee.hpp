#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cartes/Capacite.hpp"
#include "cartes/Cout.hpp"
#include "cartes/CoutAChoisir.hpp"
#include "cartes/Effet.hpp"
#include "cartes/ExigenceDeCible.hpp"
#include "codes/Zones.hpp"

// tout ce qui précède « : », et les restrictions « activate only … »
struct CoutDActivation {
    Cout mana;
    int energie = 0;                        // {E} à payer
    int vie = 0;
    bool engager = false;
    bool sacrifier = false;                 // la source
    bool exiler = false;
    bool defausserLaMain = false;
    std::vector<CoutAChoisir> aChoisir;
    bool commeUnRituel = false;
    int condition = condition_toujours;
    int nombreDeCondition = 0;
    int zone = zone_champ_de_bataille;      // d'où elle s'active
};

class CapaciteActivee : public Capacite {
public:
    CapaciteActivee(CoutDActivation cout, std::vector<Effet> effets, std::vector<ExigenceDeCible> cibles, std::string texte, int ligne);
    void projeter(int objet, int numero, REGLES& store) const override;
    const Cout& cout() const;
    int energie() const;
    const std::vector<ExigenceDeCible>& cibles() const;
    const std::string& texte() const;
    int ligne() const;
private:
    CoutDActivation cout_;
    std::vector<Effet> effets_;
    std::vector<ExigenceDeCible> cibles_;
    std::string texte_;
    int ligne_;
};


std::shared_ptr<const CapaciteActivee> lireCapaciteActivee(const std::string& ligne, const std::string& nom, int rang);

// « gains your choice of flying, vigilance, or lifelink » : une capacité par choix ; vide si pas de choix
std::vector<std::shared_ptr<const CapaciteActivee>> lireCapacitesAuChoix(const std::string& ligne, const std::string& nom);
