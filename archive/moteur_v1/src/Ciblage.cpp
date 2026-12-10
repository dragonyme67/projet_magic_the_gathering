#include "magic/Ciblage.hpp"

namespace magic {

static std::string minuscules(std::string texte) {
    const int taille = texte.size();
    for (int i = 0; i < taille; ++i) {
        if (texte[i] >= 'A' && texte[i] <= 'Z') texte[i] = texte[i] - 'A' + 'a';
    }
    return texte;
}

static bool commencePar(const std::string& texte, int debut, const std::string& motif) {
    return texte.substr(debut, motif.size()) == motif;
}

static bool finitPar(const std::string& texte, const std::string& motif) {
    return texte.size() >= motif.size() && texte.substr(texte.size() - motif.size()) == motif;
}

static bool estUneLettre(char c) {
    return c >= 'a' && c <= 'z';
}

static const std::string kPuce = "•";

int nombreDeModes(const Carte& carte) {
    int nombre = 0;
    const int taille = carte.texteOracle.size();
    for (int i = 0; i < taille; ++i) {
        if (commencePar(carte.texteOracle, i, kPuce)) ++nombre;
    }
    return nombre;
}

// texte du mode choisi, ou texte entier
static std::string texteDuMode(const Carte& carte, int mode) {
    if (nombreDeModes(carte) == 0) return carte.texteOracle;

    int numero = -1;
    int debut = 0;
    const int taille = carte.texteOracle.size();
    for (int i = 0; i <= taille; ++i) {
        const bool puce = i < taille && commencePar(carte.texteOracle, i, kPuce);
        if (i < taille && !puce) continue;
        if (numero == mode) return carte.texteOracle.substr(debut, i - debut);
        debut = i + kPuce.size();
        ++numero;
    }
    return "";
}

// sans le texte de rappel « (…) » ni les capacités accordées « "…" » : leurs cibles ne sont pas celles de la carte
static std::string sansRappelNiGuillemets(const std::string& texte) {
    std::string resultat;
    int profondeur = 0;
    bool dansGuillemets = false;
    for (char c : texte) {
        if (c == '"') dansGuillemets = !dansGuillemets;
        else if (dansGuillemets) continue;
        else if (c == '(') ++profondeur;
        else if (c == ')') --profondeur;
        else if (profondeur == 0) resultat += c;
    }
    return resultat;
}

// le mot (lettres et apostrophes) qui commence à debut
static std::string motA(const std::string& texte, int debut) {
    const int taille = texte.size();
    int fin = debut;
    while (fin < taille && (estUneLettre(texte[fin]) || texte[fin] == '\'')) ++fin;
    return texte.substr(debut, fin - debut);
}

struct TypeDeCible {
    const char* mot;
    GenreCible genre;
    int controleur;
};

static const TypeDeCible kTypes[] = {
    {"creature", GenreCible::Creature, 0},
    {"planeswalker", GenreCible::Planeswalker, 0},
    {"player", GenreCible::Joueur, 0},
    {"opponent", GenreCible::Joueur, 2},
    {"artifact", GenreCible::Artefact, 0},
    {"enchantment", GenreCible::Enchantement, 0},
    {"land", GenreCible::Terrain, 0},
    {"permanent", GenreCible::Permanent, 0},
    {"spell", GenreCible::Sort, 0},
    {"instant", GenreCible::Ephemere, 0},
    {"sorcery", GenreCible::Rituel, 0},
};

// « creature », « creatures » ; « opponent » impose aussi le contrôleur
static bool lireType(const std::string& mot, GenreCible& genre, int& controleur) {
    // « target player's library », « target opponent's hand » : la cible est le joueur
    if (mot == "player's" || mot == "opponent's") {
        genre = GenreCible::Joueur;
        controleur = mot == "opponent's" ? 2 : 0;
        return true;
    }
    for (const TypeDeCible& type : kTypes) {
        const std::string singulier = type.mot;
        if (mot != singulier && mot != singulier + "s") continue;
        genre = type.genre;
        controleur = type.controleur;
        return true;
    }
    return false;
}

// « nonland », « noncreature »
static bool lireTypeExclu(const std::string& mot, GenreCible& genre) {
    int controleur = 0;
    return mot.size() > 3 && mot.substr(0, 3) == "non" && lireType(mot.substr(3), genre, controleur) && genre != GenreCible::Joueur;
}

// reconnus pour ne pas se tromper de type, mais pas encore vérifiés par cible_legale
static const char* const kQualificatifs[] = {
    "attacking", "blocking", "tapped", "untapped", "legendary", "nonlegendary", "token", "nontoken", "basic", "nonbasic",
    "white", "blue", "black", "red", "green", "colorless", "multicolored", "monocolored", "nonwhite", "nonblue", "nonblack", "nonred", "nongreen",
};

static bool estUnQualificatif(const std::string& mot) {
    for (const char* qualificatif : kQualificatifs) {
        if (mot == qualificatif) return true;
    }
    return false;
}

static bool debutDeGroupe(const std::string& mot) {
    GenreCible genre = GenreCible::Permanent;
    int controleur = 0;
    return lireType(mot, genre, controleur) || lireTypeExclu(mot, genre) || estUnQualificatif(mot);
}

static void incomprise(Exigence& exigence, const std::string& raison) {
    if (!exigence.comprise) return;  // garder la première raison
    exigence.comprise = false;
    exigence.raison = raison;
}

static const char* const kControleurs[][2] = {
    {" you control", "1"}, {" you don't control", "2"}, {" an opponent controls", "2"}, {" your opponents control", "2"},
};

// après le type : ce qui restreint encore la cible et que cible_legale ne vérifie pas
static const char* const kConditions[] = {
    " with ", " without ", " that ", " that's ", " other than ", " named ", " of ", " in ", " from ", " you own", " controls", " control ",
    " dealt ", " attacking", " blocking",
};

// « [qualificatifs] [non<type>] type [or type]… [spell | card] [you control | …] » à partir de debut
static void lireGroupe(const std::string& texte, int debut, Exigence& exigence) {
    const int taille = texte.size();
    int i = debut;
    std::vector<GenreCible> types;
    int controleur = 0;
    while (i < taille) {
        const std::string mot = motA(texte, i);
        GenreCible genre = GenreCible::Permanent;
        int controleurDuType = 0;
        bool typeLu = false;
        if (estUnQualificatif(mot)) {
            incomprise(exigence, "qualificatif de cible non géré « " + mot + " »");
        } else if (lireTypeExclu(mot, genre)) {
            exigence.exclus.push_back(genre);
        } else if (lireType(mot, genre, controleurDuType)) {
            types.push_back(genre);
            if (controleurDuType != 0) controleur = controleurDuType;
            typeLu = true;
        } else {
            break;
        }
        i += mot.size();

        if (!typeLu) {  // un qualificatif ou un « non<type> » : le type suit (« nonland, nontoken permanent »)
            if (commencePar(texte, i, ", ") && debutDeGroupe(motA(texte, i + 2))) i += 2;
            else if (commencePar(texte, i, " ")) ++i;
            continue;
        }
        bool suite = false;
        for (const std::string separateur : {", or ", " or ", ", "}) {
            if (!commencePar(texte, i, separateur) || !debutDeGroupe(motA(texte, i + separateur.size()))) continue;
            i += separateur.size();
            suite = true;
            break;
        }
        if (!suite) break;
    }

    if (types.empty() && (motA(texte, i) == "card" || motA(texte, i) == "cards")) {
        incomprise(exigence, "cible dans une autre zone que le champ de bataille (« card »)");
        return;
    }
    if (types.empty()) {
        incomprise(exigence, "cible non reconnue « target " + texte.substr(debut, 30) + " »");
        return;
    }

    bool sort = false;
    for (GenreCible genre : types) {
        if (genre == GenreCible::Sort || genre == GenreCible::Ephemere || genre == GenreCible::Rituel) sort = true;
    }
    if (commencePar(texte, i, " spell")) {  // « creature spell »
        sort = true;
        i += motA(texte, i + 1).size() + 1;
    }
    if (sort) {
        exigence.genres = {GenreCible::Sort};
        for (GenreCible genre : types) {
            if (genre != GenreCible::Sort) exigence.typesDuSort.push_back(genre);
        }
    } else {
        exigence.genres = types;
    }

    if (commencePar(texte, i, " card")) {
        incomprise(exigence, "cible dans une autre zone que le champ de bataille (« card »)");
        exigence.genres.clear();  // mieux vaut ne rien pouvoir viser que viser un permanent à la place d'une carte
        return;
    }

    for (const auto& suffixe : kControleurs) {
        if (!commencePar(texte, i, suffixe[0])) continue;
        controleur = suffixe[1][0] - '0';
        i += std::string(suffixe[0]).size();
        break;
    }
    exigence.controleur = controleur;

    for (const char* condition : kConditions) {
        if (commencePar(texte, i, condition)) incomprise(exigence, "condition sur la cible non gérée « target " + texte.substr(debut, i - debut + 25) + " »");
    }
}

// combien de cibles le mot « target » en position debut demande ; -1 si le nombre est variable
static int nombreDeCibles(const std::string& avant) {
    for (const char* variable : {"up to one ", "up to two ", "up to three ", "up to four ", "up to x ", "any number of ", "one or two ", "one or more ", " x "}) {
        if (finitPar(avant, variable)) return -1;
    }
    if (finitPar(avant, " two ")) return 2;
    if (finitPar(avant, " three ")) return 3;
    if (finitPar(avant, " four ")) return 4;
    return 1;
}

// « the target », « that target creature », « new targets » : pas une nouvelle cible
static bool renvoiAUneCible(const std::string& avant) {
    for (const char* mot : {"the ", "that ", "new ", "a ", "its ", "single ", "same ", "each "}) {
        if (finitPar(avant, std::string(" ") + mot) || avant == mot) return true;
    }
    return false;
}

static std::vector<Exigence> exigencesDuTexte(const std::string& brut, bool aura, bool ephemere) {
    std::vector<Exigence> exigences;
    const std::string texte = minuscules(sansRappelNiGuillemets(brut));
    const int taille = texte.size();
    for (int i = 0; i < taille; ++i) {
        if (i > 0 && estUneLettre(texte[i - 1])) continue;
        Exigence exigence;
        if (aura) {
            if (!commencePar(texte, i, "enchant ")) continue;
            lireGroupe(texte, i + 8, exigence);
            exigences.push_back(exigence);
            break;
        }
        if (!ephemere || !commencePar(texte, i, "target") || (i + 6 < taille && estUneLettre(texte[i + 6]))) continue;

        const std::string avant = texte.substr(0, i);
        if (finitPar(avant, "any ") || finitPar(avant, "any other ")) {
            exigence.genres = {GenreCible::Creature, GenreCible::Planeswalker, GenreCible::Joueur};
            exigence.differente = finitPar(avant, "any other ");
            exigences.push_back(exigence);
            continue;
        }
        if (renvoiAUneCible(avant)) continue;

        exigence.differente = finitPar(avant, "another ") || finitPar(avant, "other ");
        lireGroupe(texte, i + 7, exigence);
        int nombre = nombreDeCibles(avant);
        if (nombre < 0) {
            incomprise(exigence, "nombre de cibles variable (« up to », « any number of », X)");
            nombre = 1;
        }
        for (int k = 0; k < nombre; ++k) {
            exigences.push_back(exigence);
            exigence.differente = true;
        }
    }
    return exigences;
}

static bool estUneAura(const Carte& carte) {
    return carte.ligneType.find("Aura") != std::string::npos;  // npos = introuvable
}

static bool estUnEphemere(const Carte& carte) {
    return carte.ligneType.find("Instant") != std::string::npos || carte.ligneType.find("Sorcery") != std::string::npos;
}

std::vector<Exigence> lireExigences(const Carte& carte, int mode) {
    const bool aura = estUneAura(carte);
    const bool ephemere = estUnEphemere(carte);
    if (!aura && !ephemere) return std::vector<Exigence>();
    return exigencesDuTexte(texteDuMode(carte, mode), aura, ephemere);
}

std::vector<Exigence> lireExigencesDeLEffet(const std::string& effet) {
    return exigencesDuTexte(effet, false, true);
}

std::vector<std::string> ciblesNonComprises(const std::vector<Exigence>& exigences) {
    std::vector<std::string> raisons;
    for (const Exigence& exigence : exigences) {
        if (!exigence.comprise) raisons.push_back(exigence.raison);
    }
    return raisons;
}

std::vector<std::string> ciblesNonComprises(const Carte& carte) {
    std::vector<std::string> raisons;
    const int modes = nombreDeModes(carte) > 0 ? nombreDeModes(carte) : 1;
    for (int mode = 0; mode < modes; ++mode) {
        for (const std::string& raison : ciblesNonComprises(lireExigences(carte, mode))) {
            bool dejaVue = false;
            for (const std::string& vue : raisons) {
                if (vue == raison) dejaVue = true;
            }
            if (!dejaVue) raisons.push_back(raison);
        }
    }
    return raisons;
}

}
