#pragma once

#include <memory>
#include <string>

#include "cartes/Capacite.hpp"


class Remplacement : public Capacite {
public:
    Remplacement(int genre, int sauf);
    void projeter(int objet, int numero, REGLES& store) const override;
private:
    int genre_;
    int sauf_;
};


std::shared_ptr<const Remplacement> lireRemplacement(const std::string& ligne);
