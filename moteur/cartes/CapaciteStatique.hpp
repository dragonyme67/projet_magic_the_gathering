#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cartes/Capacite.hpp"

// « Other creatures you control get +1/+1. », « Artifacts you control have hexproof. » ; qui, condition : codes/Statiques.hpp
class CapaciteStatique : public Capacite {
public:
    CapaciteStatique(int qui, std::vector<int> types, int condition, int force, int endurance, std::vector<int> motsCles);
    void projeter(int objet, int numero, REGLES& store) const override;
private:
    int qui_;
    std::vector<int> types_;
    int condition_;
    int force_;
    int endurance_;
    std::vector<int> motsCles_;
};

// ligne normalisée (LectureEffets::normaliser) ; nullptr si pas lue
std::shared_ptr<const CapaciteStatique> lireCapaciteStatique(const std::string& ligne);
