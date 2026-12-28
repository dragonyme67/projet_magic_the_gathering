#pragma once

#include <memory>
#include <string>

#include "cartes/Capacite.hpp"


class Remplacement : public Capacite {
public:
    Remplacement(int genre, int valeur);
    void projeter(int objet, int numero, REGLES& store) const override;
private:
    int genre_;
    int valeur_;        // exception, ou nombre de marqueurs
};

// « artifact spells you cast cost {1} less » : codes/ReglesPermanentes.hpp
class ReglePermanente : public Capacite {
public:
    ReglePermanente(int regle, int valeur);
    void projeter(int objet, int numero, REGLES& store) const override;
private:
    int regle_;
    int valeur_;
};


std::shared_ptr<const Remplacement> lireRemplacement(const std::string& ligne);
std::shared_ptr<const ReglePermanente> lireReglePermanente(const std::string& ligne);
