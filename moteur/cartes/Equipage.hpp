#pragma once

#include <memory>
#include <string>

#include "cartes/Capacite.hpp"

// 702.122a : « Crew N » ; résolue, le véhicule devient une créature jusqu'à la fin du tour
class Equipage : public Capacite {
public:
    explicit Equipage(int force);
    void projeter(int objet, int numero, REGLES& store) const override;
    int force() const;
private:
    int force_;
};

// « Crew 3 » sans rappel ; nullptr sinon
std::shared_ptr<const Equipage> lireEquipage(const std::string& ligne);
