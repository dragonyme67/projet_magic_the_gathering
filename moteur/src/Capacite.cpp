#include "magic/Capacite.hpp"

namespace magic {

static std::string minuscules(std::string texte) {
    const int taille = texte.size();
    for (int i = 0; i < taille; ++i) {
        if (texte[i] >= 'A' && texte[i] <= 'Z') texte[i] = texte[i] - 'A' + 'a';
    }
    return texte;
}

static bool contient(const std::string& texte, const std::string& motif) {
    const int taille = texte.size();
    const int tailleMotif = motif.size();
    for (int i = 0; i + tailleMotif <= taille; ++i) {
        if (texte.substr(i, tailleMotif) == motif) return true;
    }
    return false;
}

static bool commencePar(const std::string& texte, const std::string& motif) {
    return texte.substr(0, motif.size()) == motif;
}

static std::vector<std::string> lignes(const std::string& texte) {
    std::vector<std::string> resultat;
    std::string courante;
    for (char c : texte) {
        if (c == '\n') {
            resultat.push_back(courante);
            courante.clear();
        } else {
            courante += c;
        }
    }
    resultat.push_back(courante);
    return resultat;
}

// sans le texte de rappel entre parenthèses
static std::string sansRappel(const std::string& ligne) {
    std::string resultat;
    int profondeur = 0;
    for (char c : ligne) {
        if (c == '(') ++profondeur;
        else if (c == ')') --profondeur;
        else if (profondeur == 0) {
            // « … {E}{E} (rappel). » devient « … {E}{E}. »
            if (c == '.' && !resultat.empty() && resultat[resultat.size() - 1] == ' ') resultat = resultat.substr(0, resultat.size() - 1);
            resultat += c;
        }
    }
    int fin = resultat.size();
    while (fin > 0 && resultat[fin - 1] == ' ') --fin;
    int debut = 0;
    while (debut < fin && resultat[debut] == ' ') ++debut;
    return resultat.substr(debut, fin - debut);
}

// position de « sep » dans le texte, -1 si absent
static int position(const std::string& texte, const std::string& sep) {
    const int taille = texte.size();
    const int tailleSep = sep.size();
    for (int i = 0; i + tailleSep <= taille; ++i) {
        if (texte.substr(i, tailleSep) == sep) return i;
    }
    return -1;
}

static std::string classerDeclencheur(const std::string& condition) {
    if (commencePar(condition, "this ")) {
        if (contient(condition, " enters")) return "entre";
        if (contient(condition, " dies")) return "meurt";
        if (contient(condition, " attacks")) return "attaque";
        return "";
    }
    if (contient(condition, "beginning of your upkeep")) return "entretien_du_controleur";
    if (contient(condition, "beginning of each upkeep")) return "entretien_de_chacun";
    if (contient(condition, "beginning of your end step")) return "fin_du_controleur";
    if (contient(condition, "beginning of each end step")) return "fin_de_chacun";
    if (contient(condition, "you cast")) return "lance_sort";
    return "";
}

// le coût ne contient que des symboles {…}, « Pay » et des virgules
static bool coutSupporte(const std::string& cout) {
    std::string reste;
    int dansAccolades = 0;
    for (char c : cout) {
        if (c == '{') ++dansAccolades;
        else if (c == '}') --dansAccolades;
        else if (dansAccolades == 0) reste += c;
    }
    const std::string bas = minuscules(reste);
    int lettres = 0;
    std::string mot;
    for (char c : bas + " ") {
        if (c >= 'a' && c <= 'z') {
            mot += c;
        } else {
            if (!mot.empty() && mot != "pay") ++lettres;
            mot.clear();
        }
    }
    return lettres == 0;
}

// « +1 » → 1, « −3 » (signe moins typographique) → -3, « 0 » → 0 ; faux si ce n'est pas de la loyauté
static bool lireLoyaute(const std::string& cout, int& valeur) {
    const std::string moins = "−";
    int debut = 0;
    int signe = 1;
    if (cout.substr(0, 1) == "+") {
        debut = 1;
    } else if (cout.substr(0, 1) == "-") {
        signe = -1;
        debut = 1;
    } else if (cout.substr(0, moins.size()) == moins) {
        signe = -1;
        debut = moins.size();
    }
    if (debut >= static_cast<int>(cout.size())) return false;
    for (int i = debut; i < static_cast<int>(cout.size()); ++i) {
        if (cout[i] < '0' || cout[i] > '9') return false;
    }
    valeur = signe * std::stoi(cout.substr(debut));
    return true;
}

std::vector<Capacite> lireCapacites(const Carte& carte) {
    std::vector<Capacite> capacites;
    for (const std::string& brute : lignes(carte.texteOracle)) {
        const std::string texte = sansRappel(brute);
        if (texte.empty()) continue;
        const std::string bas = minuscules(texte);

        Capacite capacite;
        capacite.texte = texte;
        capacite.indice = capacites.size();

        if (commencePar(bas, "when ") || commencePar(bas, "whenever ") || commencePar(bas, "at the beginning of ")) {
            capacite.genre = GenreCapacite::Declenchee;
            const int virgule = position(texte, ", ");
            if (virgule < 0) continue;
            capacite.effet = texte.substr(virgule + 2);
            std::string condition = bas.substr(0, virgule);
            if (commencePar(condition, "whenever ")) condition = condition.substr(9);
            else if (commencePar(condition, "when ")) condition = condition.substr(5);
            capacite.declencheur = classerDeclencheur(condition);
            capacite.supportee = !capacite.declencheur.empty();
            capacite.facultative = contient(minuscules(capacite.effet), "you may");
            capacites.push_back(capacite);
            continue;
        }

        const int deuxPoints = position(texte, ": ");
        if (deuxPoints < 0) continue;
        const std::string cout = texte.substr(0, deuxPoints);
        capacite.effet = texte.substr(deuxPoints + 2);

        int loyaute = 0;
        if (lireLoyaute(cout, loyaute)) {
            capacite.genre = GenreCapacite::Loyaute;
            capacite.loyaute = loyaute;
        } else if (commencePar(minuscules(capacite.effet), "add ")) {
            capacite.genre = GenreCapacite::Mana;
            capacite.cout = analyserCout(cout);
        } else {
            capacite.genre = GenreCapacite::Activee;
            capacite.cout = analyserCout(cout);
            capacite.supportee = coutSupporte(cout);
        }
        capacites.push_back(capacite);
    }
    return capacites;
}

}
