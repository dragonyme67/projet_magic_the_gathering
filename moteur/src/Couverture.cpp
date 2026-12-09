#include "magic/Couverture.hpp"

#include "magic/Capacite.hpp"
#include "magic/Ciblage.hpp"
#include "magic/Cout.hpp"
#include "magic/Script.hpp"

namespace magic {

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

static std::vector<std::string> lignes(const std::string& texte) {
    std::vector<std::string> resultat;
    std::string courante;
    for (char c : texte + "\n") {
        if (c == '\n') {
            resultat.push_back(courante);
            courante.clear();
        } else {
            courante += c;
        }
    }
    return resultat;
}

static std::string sansRappel(const std::string& ligne) {
    std::string resultat;
    int profondeur = 0;
    for (char c : ligne) {
        if (c == '(') ++profondeur;
        else if (c == ')') --profondeur;
        else if (profondeur == 0) {
            if (c == '.' && !resultat.empty() && resultat[resultat.size() - 1] == ' ') resultat = resultat.substr(0, resultat.size() - 1);
            resultat += c;
        }
    }
    while (!resultat.empty() && resultat[resultat.size() - 1] == ' ') resultat = resultat.substr(0, resultat.size() - 1);
    return resultat;
}

static const char* const kMotsClesGeres[] = {
    "flying", "vigilance", "haste", "trample", "reach", "menace", "lifelink", "deathtouch", "first strike", "double strike",
    "defender", "flash", "hexproof", "indestructible",
};

// « Flying, vigilance », « Crew 2 », « Equip {1} », « Fabricate 2 », « Enchant creature », « Affinity for artifacts »
static bool ligneDeMotsCles(const std::string& texte) {
    const std::string bas = minuscules(texte);
    if (commencePar(bas, "crew ") || commencePar(bas, "equip ") || commencePar(bas, "fabricate ") || commencePar(bas, "enchant ") || bas == "affinity for artifacts") return true;

    int debut = 0;
    const int taille = bas.size();
    for (int i = 0; i <= taille; ++i) {
        if (i < taille && bas[i] != ',') continue;
        int a = debut;
        while (a < i && bas[a] == ' ') ++a;
        const std::string mot = bas.substr(a, i - a);
        bool connu = false;
        for (const char* gere : kMotsClesGeres) {
            if (mot == gere) connu = true;
        }
        if (!connu) return false;
        debut = i + 1;
    }
    return true;
}

static bool texteDAttachement(const std::string& texte) {
    const std::string bas = minuscules(texte);
    if (!commencePar(bas, "enchanted creature ") && !commencePar(bas, "equipped creature ")) return false;
    for (const char* mot : kMotsClesGeres) {
        if (bas.find(std::string(" ") + mot) != std::string::npos) return true;  // npos = introuvable
    }
    return bas.find("gets +") != std::string::npos || bas.find("gets -") != std::string::npos;
}

// « Cycling {2} », « Kicker {1}{R} », « Ward—Pay 3 life. » : un mot-clé, pas une phrase
static bool ligneDeMotCleAvecCout(const std::string& texte) {
    const std::string bas = minuscules(texte);
    if (commencePar(bas, "ward")) return true;
    return texte.find(". ") == std::string::npos && texte.find(": ") == std::string::npos && (texte.empty() || texte[texte.size() - 1] != '.');  // npos = introuvable
}

static bool effetGere(const Capacite& capacite) {
    return capacite.effet.substr(0, 9) == "Fabricate" || capacite.effet.substr(0, 16) == "Attach to target" || effetCompris(capacite.effet);
}

RapportCarte evaluerCarte(const Carte& carte) {
    RapportCarte rapport;
    if (Registre::trouver(carte)) return rapport;

    const Cout coutDeMana = analyserCout(carte.coutMana);
    if (!coutDeMana.reconnu) rapport.manques.push_back("Coût de mana " + carte.coutMana + " (symbole non géré)");

    const std::vector<Capacite> capacites = lireCapacites(carte);
    std::vector<std::string> textesDeCapacites;
    for (const Capacite& capacite : capacites) {
        textesDeCapacites.push_back(capacite.texte);
        if (!capacite.supportee) rapport.manques.push_back(capacite.texte + " (" + capacite.raison + ")");
        else if (capacite.genre != GenreCapacite::Mana && !effetGere(capacite)) rapport.manques.push_back(capacite.texte + " (effet non géré)");
        for (const std::string& raison : ciblesNonComprises(lireExigencesDeLEffet(capacite.effet))) {
            rapport.manques.push_back(capacite.texte + " (" + raison + ")");
        }
    }
    for (const std::string& raison : ciblesNonComprises(carte)) rapport.manques.push_back("Cibles du sort ou de l'aura (" + raison + ")");

    const bool sort = carte.ligneType.find("Instant") != std::string::npos || carte.ligneType.find("Sorcery") != std::string::npos;  // npos = introuvable
    for (const std::string& brute : lignes(carte.texteOracle)) {
        const std::string texte = sansRappel(brute);
        if (texte.empty() || ligneDeMotsCles(texte) || texteDAttachement(texte)) continue;
        bool estUneCapacite = false;
        for (const std::string& t : textesDeCapacites) {
            if (t == texte) estUneCapacite = true;
        }
        if (estUneCapacite) continue;
        if (sort && effetCompris(texte)) continue;
        if (minuscules(texte) == "choose one —") continue;  // les modes à puces sont lus par Ciblage (nombreDeModes)
        if (commencePar(minuscules(texte), "choose ") && texte.size() >= 3 && texte.substr(texte.size() - 3) == "—") rapport.manques.push_back(texte + " (choix de plusieurs modes non géré)");
        else if (ligneDeMotCleAvecCout(texte)) rapport.manques.push_back(texte + " (mot-clé non géré)");
        else rapport.manques.push_back(texte + (sort ? " (effet non géré)" : " (capacité statique ou autre ligne non gérée)"));
    }

    if (!rapport.manques.empty()) rapport.couverture = sort ? Couverture::NonImplementee : Couverture::Partielle;
    return rapport;
}

}
