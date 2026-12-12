#include "cartes/LectureCapacites.hpp"

#include <map>

#include "cartes/CapaciteActivee.hpp"
#include "cartes/CapaciteDeclenchee.hpp"
#include "cartes/CapaciteStatique.hpp"
#include "cartes/CapaciteLoyaute.hpp"
#include "cartes/Equipage.hpp"
#include "cartes/LectureCibles.hpp"
#include "cartes/Remplacement.hpp"
#include "codes/Declencheurs.hpp"
#include "codes/MotsCles.hpp"
#include "cartes/LectureEffets.hpp"
#include "cartes/Traduction.hpp"
#include "codes/Couleurs.hpp"
#include "codes/Types.hpp"

// 305.6 : type de terrain de base donne sa capacité, texte de rappel ignoré
static const std::map<int, int> couleursDesTerrainsDeBase = {
    {type_plaine, couleur_blanc},
    {type_ile, couleur_bleu},
    {type_marais, couleur_noir},
    {type_montagne, couleur_rouge},
    {type_foret, couleur_vert},
};

static const std::string debutMana = "{T}: Add ";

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

// « {G} », « {R} or {G} », « {W}, {U}, or {B} », « one mana of any color » ; « {R}{R} » refusé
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

std::shared_ptr<const CapaciteMana> lireCapaciteMana(const std::string& ligne) {
    if (ligne.size() <= debutMana.size() + 1 || ligne.compare(0, debutMana.size(), debutMana) != 0 || ligne.back() != '.') {
        return nullptr;
    }
    std::string produit = ligne.substr(debutMana.size(), ligne.size() - debutMana.size() - 1);
    std::vector<int> couleurs;
    if (!lireCouleurs(produit, couleurs)) {
        return nullptr;
    }
    return std::make_shared<const CapaciteMana>(couleurs);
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

// « Flying », « Flying, vigilance » ; mots-clés déjà lus par Scryfall (mots_cles)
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

// 702.108a : prouesse, capacité déclenchée implicite
static std::shared_ptr<const CapaciteDeclenchee> prouesse() {
    Effet bonus;
    bonus.genre = effet_bonus;
    bonus.sujet = sujet_source;
    bonus.force = 1;
    bonus.endurance = 1;
    return std::make_shared<const CapaciteDeclenchee>(declencheur_lancer, quoi_non_creature, std::vector<Effet>{bonus}, std::vector<ExigenceDeCible>{},
                                                      "Prowess", -1);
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
        // 702.6a : « Equip {2} », capacité activée au moment d'un rituel ; 303.4a : « Enchant creature », cible de l'aura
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
        std::shared_ptr<const CapaciteStatique> statique = sort ? nullptr : lireCapaciteStatique(normaliser(ligne, carte.nom));
        if (statique != nullptr) {
            carte.capacites.push_back(statique);
            continue;
        }
        std::shared_ptr<const CapaciteActivee> activee = lireCapaciteActivee(sansRappel(ligne), carte.nom, rang);
        if (activee != nullptr) {
            carte.capacites.push_back(activee);
            continue;
        }
        std::string lue = normaliser(ligne, carte.nom);
        // « choose one or both » : un seul mode à la fois (choix_moteur.md)
        if (sort && (lue == "choose one \xe2\x80\x94" || lue == "choose one or both \xe2\x80\x94")) {
            modal = true;
            continue;
        }
        // mode illisible gardé vide : indices alignés sur les « • » du texte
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
}
