#pragma once

#include <vector>

#include "cartes/Capacite.hpp"

class CapaciteMana : public Capacite {
public:
    explicit CapaciteMana(std::vector<int> couleurs);
    void projeter(int objet, int numero, REGLES& store) const override;
    const std::vector<int>& couleurs() const;
private:
    std::vector<int> couleurs_;
};
