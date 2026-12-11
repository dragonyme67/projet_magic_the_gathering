#pragma once

#include "codes/Refus.hpp"

struct Resultat {
    bool accepte = false;
    int refus = refus_aucun;
    int valeurDuRefus = 0;
    int premierEvenement = 0;
};
