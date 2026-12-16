#pragma once

#include <ostream>
#include <sstream>
#include <string>
#include <vector>

#include "journal/Journal.hpp"
#include "journal/LigneDeTrace.hpp"

// reçoit traces CHR++ de sa construction à sa destruction ; un seul à la fois (chr::Log est global)
// lignes : vide au départ ; leur événement n'est connu qu'à la destruction
class Enregistreur : public std::stringbuf {
public:
    Enregistreur(const Journal& journal, std::vector<LigneDeTrace>& lignes);
    ~Enregistreur() override;
    Enregistreur(const Enregistreur&) = delete;
    Enregistreur& operator=(const Enregistreur&) = delete;

protected:
    int sync() override;    // fin de ligne (std::endl)

private:
    // ligne reçue : appel d'un fait, sortie d'un fait, ou ligne à garder
    struct Recue {
        bool appel = false;
        bool sortie = false;
        std::string numero;     // premier fait : "12" de a#12(3)
        LigneDeTrace ligne;
        int evenements = 0;     // taille du journal à la réception
    };
    // fait en cours de traitement par CHR++ ; une règle = son indice dans lignes_, -1 = action du joueur
    struct Appel {
        std::string nom;
        std::string numero;
        int appelante;          // règle qui a créé ce fait
        int courante;           // dernière règle déclenchée par ce fait ; appelante si aucune
    };

    void relier();
    void rattacher();
    int regleCourante() const;
    void ajouterLigne(const LigneDeTrace& ligne, int parente);

    const Journal& journal_;
    std::vector<LigneDeTrace>& lignes_;
    std::ostream sortie_;
    int premierEvenement_;
    std::vector<Recue> recues_;
    std::vector<Appel> pile_;
    std::vector<int> parentes_;         // pour chaque ligne : règle qui l'a produite
    std::vector<int> emettrices_;       // pour chaque événement depuis premierEvenement_ : règle qui l'a ajouté
};

// « TRACE [COMMIT][c][1][regle]   Commit rule with: a#12(3, 0), b#4(1) » → trace_regle, "regle", "a(3, 0), b(1)" ; false si autre ligne
bool lireTrace(const std::string& texte, LigneDeTrace& ligne);
