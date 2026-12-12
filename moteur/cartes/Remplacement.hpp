#pragma once

#include <memory>
#include <string>

#include "cartes/Capacite.hpp"

// 614.1 : « This land enters tapped unless you control two or fewer other lands. » ; genre, sauf : codes/Remplacements.hpp
class Remplacement : public Capacite {
public:
    Remplacement(int genre, int sauf);
    void projeter(int objet, int numero, REGLES& store) const override;
private:
    int genre_;
    int sauf_;
};

// ligne normalisée ; nullptr si pas lue
std::shared_ptr<const Remplacement> lireRemplacement(const std::string& ligne);
