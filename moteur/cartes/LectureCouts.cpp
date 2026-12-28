#include "cartes/LectureCouts.hpp"

#include <stdexcept>

#include "cartes/LectureCibles.hpp"
#include "cartes/LectureEffets.hpp"
#include "cartes/Traduction.hpp"

static bool lireMana(const std::string& morceau, Cout& cout) {
    if (morceau.empty() || morceau[0] != '{' || morceau.back() != '}' || morceau.find("{X}") != std::string::npos
        || morceau.find("{E}") != std::string::npos || morceau.find("{T}") != std::string::npos) {
        return false;
    }
    try {
        Cout lu = lireCout(morceau);
        cout.generique += lu.generique;
        for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) cout.couleurs[couleur] += lu.couleurs[couleur];
    } catch (const std::exception&) {
        return false;
    }
    return true;
}

// « Pay {E}{E} », « Pay eight {E} » ; 0 si autre chose
int lireCoutEnEnergie(const std::string& morceau) {
    const std::string paye = "pay ";
    std::string texte = minuscules(morceau);
    if (!commencePar(texte, paye)) return 0;
    texte = texte.substr(paye.size());
    const std::string symbole = "{e}";
    int nombre = 0;
    while (commencePar(texte, symbole)) {
        nombre++;
        texte = texte.substr(symbole.size());
    }
    if (nombre > 0) return texte.empty() ? nombre : 0;
    int espace = texte.find(' ');
    return espace > 0 && texte.substr(espace + 1) == symbole ? lireNombre(texte.substr(0, espace)) : 0;
}

bool lireCoutAChoisir(const std::string& texte, CoutAChoisir& cout) {
    struct Verbe {
        std::string debut;
        std::string fin;
        int genre;
        int zone;
    };
    static const std::vector<Verbe> verbes = {
        {"sacrifice ", "", cout_sacrifier, zone_champ_de_bataille},
        {"discard ", "", cout_defausser, zone_main},
        {"return ", " to its owner's hand", cout_renvoyer_en_main, zone_champ_de_bataille},
        {"exile ", "", cout_exiler, zone_cimetiere},
    };
    for (const Verbe& verbe : verbes) {
        if (!commencePar(texte, verbe.debut) || !finitPar(texte, verbe.fin)) {
            continue;
        }
        std::string groupe = texte.substr(verbe.debut.size(), texte.size() - verbe.debut.size() - verbe.fin.size());
        cout.genre = verbe.genre;
        if (commencePar(groupe, "another ")) {
            groupe = groupe.substr(8);
            cout.nombre = 1;
            cout.filtre.autreQueLaSource = true;
        } else {
            const std::string nombre = mots(groupe)[0];
            cout.nombre = nombre == "x" ? nombre_x : lireNombre(nombre);
            if ((cout.nombre <= 0 && nombre != "x") || groupe.size() <= nombre.size()) {
                return false;
            }
            groupe = groupe.substr(nombre.size() + 1);
        }
        const bool autre = cout.filtre.autreQueLaSource;
        if (!lireGroupe(groupe, cout.filtre)) {
            return false;
        }
        cout.filtre.autreQueLaSource = autre || verbe.zone == zone_main;        // carte lancée encore en main
        cout.filtre.controleur = controle_toi;
        if (verbe.zone == zone_main) {
            cout.filtre.criteres.push_back({critere_zone, zone_main});
        }
        return true;
    }
    return false;
}

bool lireCoutSupplementaire(const std::string& ligne, std::vector<CoutAChoisir>& couts) {
    const std::string debut = "as an additional cost to cast this spell, ";
    CoutAChoisir cout;
    if (!commencePar(ligne, debut) || ligne.back() != '.' || !lireCoutAChoisir(ligne.substr(debut.size(), ligne.size() - debut.size() - 1), cout)) {
        return false;
    }
    couts.push_back(cout);
    return true;
}

bool lireCoutDActivation(const std::string& texte, const std::string& nom, CoutDActivation& cout) {
    for (const std::string& morceau : decouper(texte, ", ")) {
        const std::string lu = normaliser(morceau, nom);
        CoutAChoisir aChoisir;
        if (morceau == "{T}") {
            cout.engager = true;
        } else if (lu == "sacrifice this") {
            cout.sacrifier = true;
        } else if (lu == "exile this") {
            cout.exiler = true;
        } else if (lu == "discard your hand") {
            cout.defausserLaMain = true;
        } else if (commencePar(lu, "pay ") && finitPar(lu, " life")) {
            cout.vie = lireNombre(lu.substr(4, lu.size() - 9));
            if (cout.vie <= 0) return false;
        } else if (lireCoutEnEnergie(morceau) > 0) {
            cout.energie += lireCoutEnEnergie(morceau);
        } else if (lireCoutAChoisir(lu, aChoisir)) {
            cout.aChoisir.push_back(aChoisir);
        } else if (!lireMana(morceau, cout.mana)) {
            return false;
        }
    }
    return true;
}
