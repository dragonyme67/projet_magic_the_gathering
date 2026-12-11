#pragma once

#include <vector>

#include "journal/Evenement.hpp"

struct Journal {
    std::vector<Evenement> evenements;      // indice = numéro d'événement

    int ajouter(int code, int cause, int a = 0, int b = 0, int c = 0, int d = 0);
    void annulerDepuis(int numero);
};
