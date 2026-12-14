#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cartes/Capacite.hpp"
#include "cartes/Cout.hpp"
#include "cartes/Effet.hpp"
#include "cartes/ExigenceDeCible.hpp"


class CapaciteActivee : public Capacite {
public:
    CapaciteActivee(Cout cout, int energie, bool engager, bool sacrifier, bool commeUnRituel, std::vector<Effet> effets, std::vector<ExigenceDeCible> cibles,
                    std::string texte, int ligne);
    void projeter(int objet, int numero, REGLES& store) const override;
    const Cout& cout() const;
    int energie() const;                    // {E} à payer
    const std::vector<ExigenceDeCible>& cibles() const;
    const std::string& texte() const;
    int ligne() const;
private:
    Cout cout_;
    int energie_;
    bool engager_;
    bool sacrifier_;
    bool commeUnRituel_;
    std::vector<Effet> effets_;
    std::vector<ExigenceDeCible> cibles_;
    std::string texte_;
    int ligne_;
};


std::shared_ptr<const CapaciteActivee> lireCapaciteActivee(const std::string& ligne, const std::string& nom, int rang);
