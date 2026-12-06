#include "magic/Script.hpp"

namespace magic {

static std::map<std::string, std::shared_ptr<ScriptCarte>>& scripts() {
    static std::map<std::string, std::shared_ptr<ScriptCarte>> table;
    return table;
}

void Registre::enregistrer(const std::string& nom, std::shared_ptr<ScriptCarte> script) {
    scripts()[nom] = script;
}

void Registre::vider() {
    scripts().clear();
}

std::shared_ptr<ScriptCarte> Registre::trouver(const Carte& carte) {
    if (scripts().count(carte.nom) == 0) return std::shared_ptr<ScriptCarte>();
    return scripts().at(carte.nom);
}

std::vector<std::string> Registre::noms() {
    std::vector<std::string> noms;
    for (const auto& entree : scripts()) noms.push_back(entree.first);
    return noms;
}

static std::string minuscules(std::string texte) {
    const int taille = texte.size();
    for (int i = 0; i < taille; ++i) {
        if (texte[i] >= 'A' && texte[i] <= 'Z') texte[i] = texte[i] - 'A' + 'a';
    }
    return texte;
}

static bool commencePar(const std::string& texte, const std::string& motif) {
    return texte.substr(0, motif.size()) == motif;
}

// « a », « one », « two »… « 3 » ; -1 si ce n'est pas un nombre
static int lireNombre(const std::string& mot) {
    const char* noms[] = {"zero", "one", "two", "three", "four", "five", "six"};
    for (int i = 0; i < 7; ++i) {
        if (mot == noms[i]) return i;
    }
    if (mot == "a" || mot == "an") return 1;
    if (!mot.empty() && mot[0] >= '0' && mot[0] <= '9') return std::stoi(mot);
    return -1;
}

static int nombreDEnergie(const std::string& phrase) {
    int nombre = 0;
    const int taille = phrase.size();
    for (int i = 0; i + 3 <= taille; ++i) {
        if (phrase.substr(i, 3) == "{e}") ++nombre;
    }
    return nombre;
}

// une phrase simple ; faux si elle n'est pas comprise
static bool phraseGenerique(const std::string& phrase, JoueurId controleur, ObjetId source, Effets& fx) {
    if (commencePar(phrase, "you get {e}")) {
        fx.gagnerEnergie(controleur, nombreDEnergie(phrase), source);
        return true;
    }
    if (commencePar(phrase, "you gain ") && phrase.size() > 14 && phrase.substr(phrase.size() - 5) == " life") {
        const int n = lireNombre(phrase.substr(9, phrase.size() - 14));
        if (n < 0) return false;
        fx.changerVie(controleur, n, "gagner_vie", source);
        return true;
    }
    if (commencePar(phrase, "draw ") && (phrase.substr(phrase.size() - 4) == "card" || phrase.substr(phrase.size() - 5) == "cards")) {
        const int fin = phrase.find(' ', 5);  // espace après le nombre ; npos = introuvable
        if (fin < 0 || fin > static_cast<int>(phrase.size())) return false;
        const int n = lireNombre(phrase.substr(5, fin - 5));
        if (n < 0) return false;
        for (int i = 0; i < n; ++i) fx.piocher(controleur);
        return true;
    }
    if (commencePar(phrase, "scry ")) {
        const int n = lireNombre(phrase.substr(5));
        if (n < 0) return false;
        fx.surveiller(controleur, n);
        return true;
    }
    return false;
}

bool effetGenerique(const std::string& effet, JoueurId controleur, ObjetId source, Effets& fx) {
    const std::string bas = minuscules(effet);
    bool tout = true;
    std::string phrase;
    std::string sansRappel;
    int profondeur = 0;
    for (char c : bas) {
        if (c == '(') ++profondeur;
        else if (c == ')') --profondeur;
        else if (profondeur == 0) sansRappel += c;
    }
    sansRappel += ".";

    for (char c : sansRappel) {
        if (c != '.') {
            phrase += c;
            continue;
        }
        while (!phrase.empty() && phrase[0] == ' ') phrase = phrase.substr(1);
        while (!phrase.empty() && phrase[phrase.size() - 1] == ' ') phrase = phrase.substr(0, phrase.size() - 1);
        if (commencePar(phrase, "you may ")) phrase = "you " + phrase.substr(8);  // la réponse « oui » a déjà été donnée
        if (!phrase.empty() && !phraseGenerique(phrase, controleur, source, fx)) tout = false;
        phrase.clear();
    }
    return tout;
}

}
