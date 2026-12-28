#pragma once

#include <vector>

#include "cartes/Capacite.hpp"

class CapaciteMana : public Capacite {
public:
    explicit CapaciteMana(std::vector<int> couleurs, int energie = 0, int generique = 0);
    void projeter(int objet, int numero, REGLES& store) const override;
    const std::vector<int>& couleurs() const;
private:
    std::vector<int> couleurs_;
    int energie_;       // coût en plus de {T}
    int generique_;
};
