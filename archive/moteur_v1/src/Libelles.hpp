#pragma once

namespace magic {

struct Libelle {
    const char* regle;
    const char* texte;
    const char* cr;  // numéro de règle officielle, indicatif ("" si inconnu)
};

extern const Libelle kLibelles[];
extern const int kNbLibelles;

}
