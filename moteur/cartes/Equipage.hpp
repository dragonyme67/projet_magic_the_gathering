#pragma once

#include <memory>
#include <string>

#include "cartes/Capacite.hpp"

class Equipage : public Capacite {
public:
    explicit Equipage(int force);
    void projeter(int objet, int numero, REGLES& store) const override;
    int force() const;
private:
    int force_;
};

std::shared_ptr<const Equipage> lireEquipage(const std::string& ligne);
