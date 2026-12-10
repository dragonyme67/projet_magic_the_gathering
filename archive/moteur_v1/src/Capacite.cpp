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

// première position de sep hors des guillemets : « Enchanted land has "{T}: Add …" » n'est pas une capacité de l'Aura
static int position(const std::string& texte, const std::string& sep) {
    const int taille = texte.size();
    const int tailleSep = sep.size();
    bool dansGuillemets = false;
    for (int i = 0; i + tailleSep <= taille; ++i) {
        if (texte[i] == '"') dansGuillemets = !dansGuillemets;
        if (!dansGuillemets && texte.substr(i, tailleSep) == sep) return i;
    }
    return -1;
}

// « Landfall — Whenever … » : le mot de capacité n'a pas de sens pour les règles
static std::string sansMotDeCapacite(const std::string& texte) {
    const std::string tiret = " — ";
    const int fin = position(texte, tiret);
    if (fin <= 0 || commencePar(minuscules(texte), "choose ")) return texte;
    for (int i = 0; i < fin; ++i) {
        const char c = texte[i];
        const bool lettre = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == ' ' || c == '\'' || c == '-';
        if (!lettre) return texte;
    }
    return texte.substr(fin + tiret.size());
}

// les noms par lesquels le texte d'une carte parle d'elle-même, en minuscules
static std::vector<std::string> nomsDeLaCarte(const Carte& carte) {
    std::vector<std::string> noms;
    const std::string nom = minuscules(carte.nom);
    if (nom.empty()) return noms;
    noms.push_back(nom);
    const int virgule = position(nom, ", ");
    if (virgule > 0) noms.push_back(nom.substr(0, virgule));  // « Ajani, Valiant Protector » → « Ajani »
    const int espace = position(nom, " ");
    if (carte.ligneType.find("Legendary") != std::string::npos && espace > 0) noms.push_back(nom.substr(0, espace));  // npos = introuvable
    return noms;
}

// « this creature dies » ou « <nom> dies » → « dies » ; vide si la condition ne parle pas de la carte elle-même
static std::string actionDeSoi(const std::string& condition, const std::vector<std::string>& noms) {
    if (commencePar(condition, "this ")) {
        const int espace = position(condition.substr(5), " ");
        return espace < 0 ? "" : condition.substr(5 + espace + 1);
    }
    for (const std::string& nom : noms) {
        if (commencePar(condition, nom + " ")) return condition.substr(nom.size() + 1);
    }
    return "";
}

static std::string classerDeclencheur(const std::string& condition, const std::vector<std::string>& noms) {
    if (contient(condition, " or ") || contient(condition, " and ")) return "";
    const std::string action = actionDeSoi(condition, noms);
    if (action == "enters" || action == "enters the battlefield") return "entre";
    if (action == "dies") return "meurt";
    if (action == "attacks") return "attaque";
    if (condition == "at the beginning of your upkeep") return "entretien_du_controleur";
    if (condition == "at the beginning of each upkeep") return "entretien_de_chacun";
    if (condition == "at the beginning of your end step") return "fin_du_controleur";
    if (condition == "at the beginning of each end step") return "fin_de_chacun";
    if (condition == "you cast a spell") return "lance_sort";
    return "";
}

// les mots hors des symboles {…} : « Sacrifice this artifact », « Discard a card », « Pay 2 life »…
static bool coutSansMots(const std::string& cout) {
    std::string reste;
    int dansAccolades = 0;
    for (char c : cout) {
        if (c == '{') ++dansAccolades;
        else if (c == '}') --dansAccolades;
        else if (dansAccolades == 0) reste += c;
    }
    const std::string bas = minuscules(reste);
    int mots = 0;
    std::string mot;
    for (char c : bas + " ") {
        if (c >= 'a' && c <= 'z') {
            mot += c;
        } else {
            if (!mot.empty() && mot != "pay") ++mots;
            mot.clear();
        }
    }
    return mots == 0;
}

static const char* const kNombres[] = {
    "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten",
    "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen", "twenty",
};

// « Pay six {E} » → « Pay {E}{E}{E}{E}{E}{E} » : l'énergie en toutes lettres devient des symboles
static std::string energieEnSymboles(const std::string& cout) {
    const std::string bas = minuscules(cout);
    for (int n = 0; n < 21; ++n) {
        const std::string motif = std::string("pay ") + kNombres[n] + " {e}";
        const int debut = position(bas, motif);
        if (debut < 0) continue;
        std::string symboles;
        for (int i = 0; i < n; ++i) symboles += "{E}";
        return energieEnSymboles(cout.substr(0, debut) + "Pay " + symboles + cout.substr(debut + motif.size()));
    }
    return cout;
}

struct CoutNonGere {
    const char* mot;
    const char* libelle;
};

static const CoutNonGere kCoutsNonGeres[] = {
    {"sacrifice", "sacrifier"}, {"discard", "se défausser"}, {"life", "payer des points de vie"}, {"exile", "exiler"},
    {"return", "renvoyer une carte"}, {"remove", "retirer des marqueurs"}, {"put", "mettre des marqueurs"}, {"tap", "engager d'autres permanents"},
    {"reveal", "révéler une carte"},
};

// vide si le coût est géré, sinon la raison
static std::string raisonDuCout(const std::string& texte, const Cout& cout) {
    if (!cout.reconnu) {
        std::string symboles;
        for (const std::string& symbole : cout.symbolesInconnus) symboles += symbole;
        return "symbole de coût non géré " + symboles;
    }
    if (coutSansMots(texte)) return "";
    const std::string bas = minuscules(texte);
    std::string libelles;
    for (const CoutNonGere& nonGere : kCoutsNonGeres) {
        if (!contient(bas, nonGere.mot)) continue;
        libelles += (libelles.empty() ? "" : ", ") + std::string(nonGere.libelle);
    }
    return libelles.empty() ? "coût non géré" : "coût non géré : " + libelles;
}

// seule « Activate only as a sorcery » est appliquée (rituel)
static bool restrictionNonGeree(const std::string& effet) {
    std::string bas = minuscules(effet);
    const std::string rituel = "activate only as a sorcery";
    for (int i = position(bas, rituel); i >= 0; i = position(bas, rituel)) bas = bas.substr(0, i) + bas.substr(i + rituel.size());
    return contient(bas, "activate only") || contient(bas, "activate no more than") || contient(bas, "activate this ability only");
}

// « Add {G}. », « Add {R} or {G}. », « Add {W}, {U}, or {B}. », « Add one mana of any color. »
// La capacité produit UN mana au choix : « Add {C}{C} » ou « Add two mana… » ne sont pas gérés
static bool effetDeManaGere(const std::string& effet) {
    const std::string bas = minuscules(effet);
    if (bas == "add one mana of any color.") return true;
    if (!commencePar(bas, "add {")) return false;
    int i = 4;
    const int taille = bas.size();
    while (true) {
        if (i + 2 >= taille || bas[i] != '{' || bas[i + 2] != '}') return false;
        Mana mana = Mana::Nombre;
        std::string symbole = effet.substr(i + 1, 1);
        if (!manaDepuisSymbole(symbole, mana)) return false;
        i += 3;
        if (bas.substr(i) == ".") return true;
        if (commencePar(bas.substr(i), ", or ")) i += 5;
        else if (commencePar(bas.substr(i), " or ")) i += 4;
        else if (commencePar(bas.substr(i), ", ")) i += 2;
        else return false;
    }
}

// « Equip {2} », « Fabricate 1 » → 2, 1 ; -1 sinon (« Equip legendary creature {3} », « Equip—Pay {E}{E} »)
static int valeurDuMotCle(const std::string& bas, const std::string& motCle) {
    const std::string debut = motCle + " ";
    if (!commencePar(bas, debut)) return -1;
    std::string reste = bas.substr(debut.size());
    if (commencePar(reste, "{") && reste.size() >= 3 && reste[reste.size() - 1] == '}') reste = reste.substr(1, reste.size() - 2);
    if (reste.empty()) return -1;
    for (char c : reste) {
        if (c < '0' || c > '9') return -1;
    }
    return std::stoi(reste);
}

static bool lireLoyaute(const std::string& cout, int& valeur, bool& variable) {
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
    variable = false;
    if (debut >= static_cast<int>(cout.size())) return false;
    if (debut > 0 && cout.substr(debut) == "X") {
        variable = true;
        valeur = 0;
        return true;
    }
    for (int i = debut; i < static_cast<int>(cout.size()); ++i) {
        if (cout[i] < '0' || cout[i] > '9') return false;
    }
    valeur = signe * std::stoi(cout.substr(debut));
    return true;
}

static void nonSupportee(Capacite& capacite, const std::string& raison) {
    if (!capacite.supportee) return;  // garder la première raison
    capacite.supportee = false;
    capacite.raison = raison;
}

std::vector<Mana> Capacite::mana() const {
    std::vector<Mana> resultat;
    if (contient(minuscules(effet), "one mana of any color")) {
        for (int i = 0; i < kNbMana - 1; ++i) resultat.push_back(static_cast<Mana>(i));
        return resultat;
    }
    const int taille = effet.size();
    for (int i = 0; i < taille && effet[i] != '.'; ++i) {
        Mana mana = Mana::Nombre;
        if (effet[i] == '{' && i + 2 < taille && manaDepuisSymbole(effet.substr(i + 1, 1), mana)) resultat.push_back(mana);
    }
    return resultat;
}

std::vector<Capacite> lireCapacites(const Carte& carte) {
    std::vector<Capacite> capacites;
    const std::vector<std::string> noms = nomsDeLaCarte(carte);
    int rangDeLigne = -1;
    for (const std::string& brute : lignes(carte.texteOracle)) {
        ++rangDeLigne;
        std::string ligne = sansRappel(brute);
        // « ({T}: Add {W}.) » : tout le texte d'un terrain de base est un rappel
        if (ligne.empty() && brute.size() > 2 && brute[0] == '(' && contient(brute, ": Add ")) ligne = brute.substr(1, brute.size() - 2);
        if (ligne.empty()) continue;
        const std::string texte = sansMotDeCapacite(ligne);
        const std::string bas = minuscules(texte);

        Capacite capacite;
        capacite.texte = ligne;
        capacite.indice = capacites.size();
        capacite.ligne = rangDeLigne;

        if (commencePar(bas, "equip ") || commencePar(bas, "equip—")) {
            const int valeur = valeurDuMotCle(bas, "equip");
            capacite.genre = GenreCapacite::Activee;
            capacite.effet = "Attach to target creature you control.";
            capacite.rituel = true;
            if (valeur >= 0) capacite.cout = analyserCout("{" + std::to_string(valeur) + "}");
            else nonSupportee(capacite, "Equip avec condition ou coût non géré");
            capacites.push_back(capacite);
            continue;
        }
        if (commencePar(bas, "fabricate ") && valeurDuMotCle(bas, "fabricate") > 0) {
            capacite.genre = GenreCapacite::Declenchee;
            capacite.effet = "Fabricate " + std::to_string(valeurDuMotCle(bas, "fabricate")) + ".";
            capacite.declencheur = "entre";
            capacites.push_back(capacite);
            continue;
        }

        if (commencePar(bas, "when ") || commencePar(bas, "whenever ") || commencePar(bas, "at the beginning of ")) {
            capacite.genre = GenreCapacite::Declenchee;
            const int virgule = position(texte, ", ");
            if (virgule < 0) continue;
            capacite.effet = texte.substr(virgule + 2);
            std::string condition = bas.substr(0, virgule);
            if (commencePar(condition, "whenever ")) condition = condition.substr(9);
            else if (commencePar(condition, "when ")) condition = condition.substr(5);
            capacite.declencheur = classerDeclencheur(condition, noms);
            capacite.facultative = contient(minuscules(capacite.effet), "you may");
            if (capacite.declencheur.empty()) nonSupportee(capacite, "déclencheur non géré");
            if (commencePar(minuscules(capacite.effet), "if ")) nonSupportee(capacite, "condition « if » non gérée");
            capacites.push_back(capacite);
            continue;
        }

        const int deuxPoints = position(texte, ": ");
        if (deuxPoints < 0) continue;
        const std::string cout = energieEnSymboles(texte.substr(0, deuxPoints));
        if (contient(cout, ". ")) continue;  // le « : » est au milieu d'une phrase, pas après un coût
        capacite.effet = texte.substr(deuxPoints + 2);
        const std::string effetBas = minuscules(capacite.effet);

        int loyaute = 0;
        bool loyauteX = false;
        if (lireLoyaute(cout, loyaute, loyauteX)) {
            capacite.genre = GenreCapacite::Loyaute;
            capacite.loyaute = loyaute;
            capacite.rituel = true;
            if (loyauteX) nonSupportee(capacite, "loyauté X non gérée");
        } else {
            capacite.genre = commencePar(effetBas, "add ") ? GenreCapacite::Mana : GenreCapacite::Activee;
            capacite.cout = analyserCout(cout);
            capacite.rituel = contient(effetBas, "activate only as a sorcery");
            const std::string raison = raisonDuCout(cout, capacite.cout);
            if (!raison.empty()) nonSupportee(capacite, raison);
            if (capacite.genre == GenreCapacite::Mana && !effetDeManaGere(capacite.effet)) nonSupportee(capacite, "effet de mana non géré");
        }
        if (restrictionNonGeree(capacite.effet)) nonSupportee(capacite, "restriction d'activation non gérée");
        capacites.push_back(capacite);
    }
    return capacites;
}

std::string texteAffiche(const Carte& carte, const Capacite& capacite) {
    if (carte.texteImprime.empty()) return capacite.texte;
    const std::vector<std::string> imprimees = lignes(carte.texteImprime);
    if (imprimees.size() != lignes(carte.texteOracle).size() || capacite.ligne >= static_cast<int>(imprimees.size())) return capacite.texte;
    std::string texte = imprimees[capacite.ligne];
    // « ({T} : Ajoutez {W}.) » : le texte d'un terrain de base est entièrement un rappel
    if (texte.size() > 2 && texte[0] == '(' && texte[texte.size() - 1] == ')') texte = texte.substr(1, texte.size() - 2);
    return texte;
}

}
