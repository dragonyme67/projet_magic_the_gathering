#pragma once

#include <ostream>
#include <sstream>
#include <string>
#include <vector>

#include "journal/Journal.hpp"
#include "journal/LigneDeTrace.hpp"

// reçoit traces CHR++ de sa construction à sa destruction ; un seul à la fois (chr::Log est global)
class Enregistreur : public std::stringbuf {
public:
    Enregistreur(const Journal& journal, std::vector<LigneDeTrace>& lignes);
    ~Enregistreur() override;
    Enregistreur(const Enregistreur&) = delete;
    Enregistreur& operator=(const Enregistreur&) = delete;

protected:
    int sync() override;    // fin de ligne (std::endl)

private:
    const Journal& journal_;
    std::vector<LigneDeTrace>& lignes_;
    std::ostream sortie_;
};

// « TRACE [COMMIT][c][1][regle]   Commit rule with: a#12(3, 0), b#4(1) » → trace_regle, "regle", "a(3, 0), b(1)" ; false si autre ligne
bool lireTrace(const std::string& texte, LigneDeTrace& ligne);
