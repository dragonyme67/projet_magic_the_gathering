#include "store/Enregistreur.hpp"

#include <iostream>

#include "codes/GenresDeTrace.hpp"
#include "store/TraceActive.hpp"

Enregistreur::Enregistreur(const Journal& journal, std::vector<LigneDeTrace>& lignes) : journal_(journal), lignes_(lignes), sortie_(this) {
    chr::Log::set_output(sortie_);
    chr::Log::register_flags(chr::Log::COMMIT | chr::Log::INSERT | chr::Log::REMOVE);
    traceActive = true;
}

Enregistreur::~Enregistreur() {
    traceActive = false;
    chr::Log::unregister_flags(chr::Log::ALL);
    chr::Log::set_output(std::cerr);
}

int Enregistreur::sync() {
    LigneDeTrace ligne;
    if (lireTrace(str(), ligne)) {
        ligne.evenement = journal_.evenements.size();
        lignes_.push_back(ligne);
    }
    str("");
    return 0;
}

// a#12(3) → a(3)
static std::string sansNumeros(const std::string& faits) {
    std::string texte;
    bool numero = false;
    for (char c : faits) {
        if (c == '#') {
            numero = true;
        } else if (numero && c >= '0' && c <= '9') {
            continue;
        } else {
            numero = false;
            if (c != '\n') {
                texte += c;
            }
        }
    }
    return texte;
}

bool lireTrace(const std::string& texte, LigneDeTrace& ligne) {
    const std::string marques[] = {"Commit rule with: ", "New constraint inserted: ", "Remove constraint: "};
    const int genres[] = {trace_regle, trace_fait_ajoute, trace_fait_retire};
    for (int i = 0; i < 3; i++) {
        size_t position = texte.find(marques[i]);
        if (position == std::string::npos) {
            continue;
        }
        ligne.genre = genres[i];
        ligne.faits = sansNumeros(texte.substr(position + marques[i].size()));
        if (ligne.genre == trace_regle) {
            size_t fin = texte.rfind(']', position);
            size_t debut = texte.rfind('[', fin);
            ligne.regle = texte.substr(debut + 1, fin - debut - 1);
        }
        return true;
    }
    return false;
}
