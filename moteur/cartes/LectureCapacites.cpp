#include "cartes/LectureCapacites.hpp"

#include <map>

#include "cartes/CapaciteActivee.hpp"
#include "cartes/CapaciteDeclenchee.hpp"
#include "cartes/CapaciteStatique.hpp"
#include "cartes/CapaciteLoyaute.hpp"
#include "cartes/Equipage.hpp"
#include "cartes/LectureCibles.hpp"
#include "cartes/LectureCouts.hpp"
#include "cartes/Remplacement.hpp"
#include "codes/Declencheurs.hpp"
#include "codes/MotsCles.hpp"
#include "cartes/LectureEffets.hpp"
#include "cartes/Traduction.hpp"
#include "codes/Couleurs.hpp"
#include "codes/Types.hpp"

static const std::map<int, int> couleursDesTerrainsDeBase = {
    {type_plaine, couleur_blanc},
    {type_ile, couleur_bleu},
    {type_marais, couleur_noir},
    {type_montagne, couleur_rouge},
    {type_foret, couleur_vert},
};

static const std::string debutDuMana = ": Add ";

std::vector<std::string> lignes(const std::string& texte) {
    std::vector<std::string> resultat;
    std::string courante;
    for (char c : texte) {
        if (c != '\n') {
            courante += c;
        } else {
            resultat.push_back(courante);
            courante = "";
        }
    }
    resultat.push_back(courante);
    return resultat;
}

std::shared_ptr<const CapaciteMana> capaciteImplicite(int type) {
    if (couleursDesTerrainsDeBase.count(type) == 0) {
        return nullptr;
    }
    return std::make_shared<const CapaciteMana>(std::vector<int>{couleursDesTerrainsDeBase.at(type)});
}

bool lireCouleurs(const std::string& produit, std::vector<int>& couleurs) {
    if (produit == "one mana of any color") {
        couleurs = {couleur_blanc, couleur_bleu, couleur_noir, couleur_rouge, couleur_vert};
        return true;
    }
    for (std::string mot : mots(produit)) {
        if (!mot.empty() && mot.back() == ',') {
            mot.pop_back();
        }
        int couleur = 0;
        if (mot == "or") {
            continue;
        }
        if (mot.size() != 3 || mot[0] != '{' || mot[2] != '}' || !codeDeLaCouleur(mot.substr(1, 1), couleur)) {
            return false;
        }
        couleurs.push_back(couleur);
    }
    return !couleurs.empty();
}

// « {T}: Add {C}. », « {T}, Pay {E}: Add one mana of any color. »
std::shared_ptr<const CapaciteMana> lireCapaciteMana(const std::string& ligne) {
    const int debut = ligne.find(debutDuMana);
    CoutDActivation cout;
    if (debut <= 0 || ligne.back() != '.' || !lireCoutDActivation(ligne.substr(0, debut), "", cout) || !cout.engager) {
        return nullptr;
    }
    const bool autreCout = cout.sacrifier || cout.exiler || cout.defausserLaMain || cout.vie > 0 || !cout.aChoisir.empty();
    for (int nombre : cout.mana.couleurs) {
        if (nombre > 0) return nullptr;
    }
    const int position = debut + debutDuMana.size();
    std::vector<int> couleurs;
    if (autreCout || !lireCouleurs(ligne.substr(position, ligne.size() - position - 1), couleurs)) {
        return nullptr;
    }
    return std::make_shared<const CapaciteMana>(couleurs, cout.energie, cout.mana.generique);
}

std::vector<std::shared_ptr<const Capacite>> lireCapacites(const std::string& texteOracle, const std::vector<int>& types) {
    std::vector<std::shared_ptr<const Capacite>> capacites;
    for (int type : types) {
        std::shared_ptr<const CapaciteMana> implicite = capaciteImplicite(type);
        if (implicite != nullptr) {
            capacites.push_back(implicite);
        }
    }
    for (const std::string& ligne : lignes(texteOracle)) {
        std::shared_ptr<const CapaciteMana> mana = lireCapaciteMana(ligne);
        if (mana != nullptr) {
            capacites.push_back(mana);
        }
    }
    return capacites;
}

bool estUneLigneDeMotsCles(const std::string& ligne) {
    std::string texte = minuscules(sansRappel(ligne));
    for (const std::string& nom : decouper(texte, ", ")) {
        int code = 0;
        if (!codeDuMotCle(nom, code)) {
            return false;
        }
    }
    return !texte.empty();
}


static bool contient(const std::vector<int>& codes, int code) {
    for (int present : codes) {
        if (present == code) {
            return true;
        }
    }
    return false;
}

static std::shared_ptr<const CapaciteDeclenchee> prouesse() {
    Effet bonus;
    bonus.genre = effet_bonus;
    bonus.sujet = sujet_source;
    bonus.force = 1;
    bonus.endurance = 1;
    return std::make_shared<const CapaciteDeclenchee>(Declenchement{{{declencheur_lancer, quoi_non_creature}}}, std::vector<Effet>{bonus}, std::vector<ExigenceDeCible>{},
                                                      "Prowess", -1);
}

// « sacrifice X creatures », sans {X} dans le coût : X suit le nombre de cibles, et non l'inverse
static void relierXAuCout(Carte& carte) {
    for (const CoutAChoisir& cout : carte.coutsAChoisir) {
        for (ExigenceDeCible& cible : carte.cibles) {
            if (cout.nombre == nombre_x && cible.maximum == nombre_x) {
                cible.minimum = 0;
                cible.maximum = nombre_de_sacrifices;
            }
        }
    }
}

void lireTexte(Carte& carte, const std::string& texteOracle) {
    carte.capacites = lireCapacites(texteOracle, carte.types);
    if (contient(carte.motsCles, mot_cle_prouesse)) {
        carte.capacites.push_back(prouesse());
    }
    const bool sort = contient(carte.types, type_ephemere) || contient(carte.types, type_rituel);
    bool modal = false;
    std::vector<std::string> lues = lignes(texteOracle);
    for (int rang = 0; rang < lues.size(); rang++) {
        const std::string& ligne = lues[rang];
        if (sansRappel(ligne).empty() || lireCapaciteMana(ligne) != nullptr || estUneLigneDeMotsCles(ligne)) {
            continue;
        }
        std::shared_ptr<const CapaciteDeclenchee> declenchee = lireFabrication(sansRappel(ligne), rang);
        if (declenchee == nullptr) declenchee = lireCapaciteDeclenchee(sansRappel(ligne), carte.nom, rang);
        if (declenchee != nullptr) {
            carte.capacites.push_back(declenchee);
            continue;
        }
        if (commencePar(sansRappel(ligne), "Equip {")) {
            std::shared_ptr<const CapaciteActivee> equiper = lireCapaciteActivee(
                sansRappel(ligne).substr(6) + ": Attach this to target creature you control. Activate only as a sorcery.", carte.nom, rang);
            if (equiper != nullptr) {
                carte.capacites.push_back(equiper);
                continue;
            }
        }
        ExigenceDeCible enchanter;
        if (commencePar(sansRappel(ligne), "Enchant ") && lireCible("target " + minuscules(sansRappel(ligne).substr(8)), enchanter)) {
            carte.cibles.push_back(enchanter);
            continue;
        }
        std::shared_ptr<const CapaciteLoyaute> loyaute = lireCapaciteLoyaute(sansRappel(ligne), carte.nom, rang);
        if (loyaute != nullptr) {
            carte.capacites.push_back(loyaute);
            std::shared_ptr<const CapaciteDeclenchee> embleme = lireEmbleme(sansRappel(ligne), rang);
            if (embleme != nullptr) carte.capacites.push_back(embleme);
            continue;
        }
        std::shared_ptr<const Equipage> equipage = lireEquipage(sansRappel(ligne));
        if (equipage != nullptr) {
            carte.capacites.push_back(equipage);
            continue;
        }
        std::shared_ptr<const Remplacement> remplacement = sort ? nullptr : lireRemplacement(normaliser(ligne, carte.nom));
        if (remplacement != nullptr) {
            carte.capacites.push_back(remplacement);
            continue;
        }
        std::shared_ptr<const ReglePermanente> regle = sort ? nullptr : lireReglePermanente(normaliser(ligne, carte.nom));
        if (regle != nullptr) {
            carte.capacites.push_back(regle);
            continue;
        }
        if (sort && lireCoutSupplementaire(normaliser(ligne, carte.nom), carte.coutsAChoisir)) {
            continue;
        }
        std::shared_ptr<const CapaciteStatique> statique = sort ? nullptr : lireCapaciteStatique(normaliser(ligne, carte.nom));
        if (statique != nullptr) {
            carte.capacites.push_back(statique);
            continue;
        }
        const std::vector<std::shared_ptr<const CapaciteActivee>> auChoix = lireCapacitesAuChoix(sansRappel(ligne), carte.nom);
        if (!auChoix.empty()) {
            carte.capacites.insert(carte.capacites.end(), auChoix.begin(), auChoix.end());
            continue;
        }
        std::shared_ptr<const CapaciteActivee> activee = lireCapaciteActivee(sansRappel(ligne), carte.nom, rang);
        if (activee != nullptr) {
            carte.capacites.push_back(activee);
            continue;
        }
        std::string lue = normaliser(ligne, carte.nom);
        if (sort && (lue == "choose one \xe2\x80\x94" || lue == "choose one or both \xe2\x80\x94")) {
            modal = true;
            continue;
        }
        if (sort && modal && commencePar(lue, "\xe2\x80\xa2 ")) {
            Mode mode;
            if (!lireEffets(lue.substr(4), mode.effets, mode.cibles)) {
                mode = Mode();
                carte.lignesNonLues.push_back(ligne);
            }
            carte.modes.push_back(mode);
            continue;
        }
        if (!sort || !lireEffets(lue, carte.effets, carte.cibles)) {
            carte.lignesNonLues.push_back(ligne);
        }
    }
    relierXAuCout(carte);
}
