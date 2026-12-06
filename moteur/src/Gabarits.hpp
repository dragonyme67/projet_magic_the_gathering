#pragma once

namespace magic {

struct Gabarit {
    const char* regle;
    const char* texte;
    const char* cr;  // numéro de règle officielle, indicatif ("" si inconnu)
};

extern const Gabarit kGabarits[];
extern const int kNbGabarits;

}
