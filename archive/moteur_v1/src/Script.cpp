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
// `operation` nul : on vérifie seulement que la phrase est comprise
static bool phraseGenerique(const std::string& phrase, JoueurId controleur, ObjetId source, Operation* operation) {
    if (commencePar(phrase, "you get {e}")) {
        if (operation != nullptr) operation->gagnerEnergie(controleur, nombreDEnergie(phrase), source);
        return true;
    }
    if (commencePar(phrase, "you gain ") && phrase.size() > 14 && phrase.substr(phrase.size() - 5) == " life") {
        const int n = lireNombre(phrase.substr(9, phrase.size() - 14));
        if (n < 0) return false;
        if (operation != nullptr) operation->changerVie(controleur, n, "gagner_vie", source);
        return true;
    }
    if (commencePar(phrase, "draw ") && (phrase.substr(phrase.size() - 4) == "card" || phrase.substr(phrase.size() - 5) == "cards")) {
        const int fin = phrase.find(' ', 5);  // espace après le nombre ; npos = introuvable
        if (fin < 0 || fin > static_cast<int>(phrase.size())) return false;
        const int n = lireNombre(phrase.substr(5, fin - 5));
        if (n < 0) return false;
        if (operation != nullptr) {
            for (int i = 0; i < n; ++i) operation->piocher(controleur);
        }
        return true;
    }
    if (commencePar(phrase, "scry ")) {
        const int n = lireNombre(phrase.substr(5));
        if (n < 0) return false;
        if (operation != nullptr) operation->surveiller(controleur, n);
        return true;
    }
    return false;
}

static bool lirePhrases(const std::string& effet, JoueurId controleur, ObjetId source, Operation* operation) {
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
        if (!phrase.empty() && !phraseGenerique(phrase, controleur, source, operation)) tout = false;
        phrase.clear();
    }
    return tout;
}


bool effetGenerique(const std::string& effet, JoueurId controleur, ObjetId source, Operation& operation) {
    return lirePhrases(effet, controleur, source, &operation);
}

bool effetCompris(const std::string& effet) {
    return lirePhrases(effet, 0, kAucunObjet, nullptr);
}

// +2/+2, -1/-0, −3/−3 (signe moins typographique) en position `debut` du texte ; faux si ce n'est pas ce format
static bool lireBonus(const std::string& texte, int debut, int& force, int& endurance) {
    const std::string moins = "−";
    int valeurs[2] = {0, 0};
    int i = debut;
    for (int k = 0; k < 2; ++k) {
        int signe = 1;
        if (i < static_cast<int>(texte.size()) && texte[i] == '+') {
            ++i;
        } else if (i < static_cast<int>(texte.size()) && texte[i] == '-') {
            signe = -1;
            ++i;
        } else if (texte.substr(i, moins.size()) == moins) {
            signe = -1;
            i += moins.size();
        } else {
            return false;
        }
        int chiffres = 0;
        int nombre = 0;
        while (i < static_cast<int>(texte.size()) && texte[i] >= '0' && texte[i] <= '9') {
            nombre = nombre * 10 + (texte[i] - '0');
            ++i;
            ++chiffres;
        }
        if (chiffres == 0) return false;
        valeurs[k] = signe * nombre;
        if (k == 0) {
            if (i >= static_cast<int>(texte.size()) || texte[i] != '/') return false;
            ++i;
        }
    }
    force = valeurs[0];
    endurance = valeurs[1];
    return true;
}

static const char* const kMotsCles[] = {"flying", "vigilance", "haste", "trample", "reach", "menace", "lifelink", "deathtouch", "first strike", "double strike", "indestructible", "hexproof"};

void installerEffetsDAttachement(const Carte& carte, ObjetId objet, Operation& operation) {
    std::string ligne;
    std::vector<std::string> lignes;
    for (char c : carte.texteOracle + "\n") {
        if (c == '\n') {
            lignes.push_back(minuscules(ligne));
            ligne.clear();
        } else {
            ligne += c;
        }
    }

    for (const std::string& texte : lignes) {
        if (!commencePar(texte, "enchanted creature ") && !commencePar(texte, "equipped creature ")) continue;

        EffetContinu modele;
        modele.source = objet;
        modele.portee = PorteeEffet::ObjetAttache;
        modele.duree = DureeEffet::TantQueSource;

        const int taille = texte.size();
        for (int i = 0; i < taille; ++i) {
            int force = 0;
            int endurance = 0;
            if (texte.substr(i, 5) == "gets " && lireBonus(texte, i + 5, force, endurance)) {
                EffetContinu effet = modele;
                effet.genre = GenreEffet::Statistiques;
                effet.force = force;
                effet.endurance = endurance;
                operation.ajouterEffet(effet);
            }
        }
        for (const char* mot : kMotsCles) {
            const std::string motif = std::string(" ") + mot;
            const int tailleMotif = motif.size();
            for (int i = 0; i + tailleMotif <= taille; ++i) {
                const bool apres = i + tailleMotif == taille || texte[i + tailleMotif] == '.' || texte[i + tailleMotif] == ' ' || texte[i + tailleMotif] == ',';
                const bool precede = i >= 4 && (texte.substr(i - 4, 4) == " has" || texte.substr(i - 4, 4) == "ains" || texte.substr(i - 4, 4) == "and ");
                if (texte.substr(i, tailleMotif) == motif && apres && precede) {
                    EffetContinu effet = modele;
                    effet.genre = GenreEffet::MotCle;
                    std::string nom = mot;
                    nom[0] = nom[0] - 'a' + 'A';
                    effet.valeur = nom;
                    operation.ajouterEffet(effet);
                }
            }
        }
    }
}

}
