#include "textes/Explication.hpp"

#include "textes/TextesDesEvenements.hpp"

std::vector<int> chaineDesCauses(const Journal& journal, int numero) {
    std::vector<int> remontee;
    // cause toujours antérieure : remontée finit
    while (numero >= 0 && numero < journal.evenements.size()) {
        remontee.push_back(numero);
        int cause = journal.evenements[numero].cause;
        numero = cause < numero ? cause : -1;
    }
    std::vector<int> chaine;
    for (int i = remontee.size() - 1; i >= 0; i--) {
        chaine.push_back(remontee[i]);
    }
    return chaine;
}

std::string explication(const Etat& etat, const Journal& journal, int numero) {
    std::string texte;
    for (int cause : chaineDesCauses(journal, numero)) {
        if (!texte.empty()) {
            texte += " → ";
        }
        texte += phraseDeLEvenement(etat, journal.evenements[cause]);
    }
    return texte;
}
