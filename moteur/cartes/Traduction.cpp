#include "cartes/Traduction.hpp"

#include <map>

#include "codes/Couleurs.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Types.hpp"

static const std::map<std::string, int> typesScryfall = {
    {"Artifact", type_artefact},
    {"Creature", type_creature},
    {"Enchantment", type_enchantement},
    {"Instant", type_ephemere},
    {"Sorcery", type_rituel},
    {"Land", type_terrain},
    {"Planeswalker", type_planeswalker},
    {"Basic", type_de_base},
    {"Legendary", type_legendaire},
    {"Vehicle", type_vehicule},
    {"Equipment", type_equipement},
    {"Aura", type_aura},
    {"Plains", type_plaine},
    {"Island", type_ile},
    {"Swamp", type_marais},
    {"Mountain", type_montagne},
    {"Forest", type_foret},
    {"Artificer", type_artificier},
    {"Dwarf", type_nain},
    {"Assembly-Worker", type_ouvrier_specialise},
    {"Servo", type_servo},
    {"Thopter", type_thopter},
    {"Construct", type_construct},
    {"Beast", type_bete},
    {"Elemental", type_elemental},
};

static const std::map<std::string, int> motsClesScryfall = {
    {"Flying", mot_cle_vol},
    {"Reach", mot_cle_portee},
    {"Vigilance", mot_cle_vigilance},
    {"Lifelink", mot_cle_lien_de_vie},
    {"Haste", mot_cle_celerite},
    {"Defender", mot_cle_defenseur},
    {"Deathtouch", mot_cle_contact_mortel},
    {"First strike", mot_cle_initiative},
    {"Double strike", mot_cle_double_initiative},
    {"Trample", mot_cle_pietinement},
    {"Menace", mot_cle_menace},
    {"Flash", mot_cle_flash},
    {"Prowess", mot_cle_prouesse},
    {"Enchant", mot_cle_enchanter},
    {"Affinity", mot_cle_affinite},
    {"Landfall", mot_cle_toucher_terre},
    {"Fight", mot_cle_combattre},
    {"Mill", mot_cle_meuler},
    {"Scry", mot_cle_regard},
    {"Indestructible", mot_cle_indestructible},
    {"Hexproof", mot_cle_defense_talismanique},
};

static const std::map<std::string, int> couleursScryfall = {
    {"W", couleur_blanc},
    {"U", couleur_bleu},
    {"B", couleur_noir},
    {"R", couleur_rouge},
    {"G", couleur_vert},
    {"C", couleur_incolore},
};

static bool estUnNombreEcrit(const std::string& mot) {
    for (char c : mot) {
        if (c < '0' || c > '9') {
            return false;
        }
    }
    return mot.size() <= 3;
}

std::vector<std::string> mots(const std::string& texte) {
    std::vector<std::string> resultat;
    std::string courant;
    for (char c : texte) {
        if (c != ' ') {
            courant += c;
        } else if (!courant.empty()) {
            resultat.push_back(courant);
            courant = "";
        }
    }
    if (!courant.empty()) {
        resultat.push_back(courant);
    }
    return resultat;
}

std::vector<int> typesDeLaLigne(const std::string& ligneType) {
    std::vector<int> types;
    for (const std::string& mot : mots(ligneType)) {
        if (typesScryfall.count(mot) > 0) {
            types.push_back(typesScryfall.at(mot));
        }
    }
    return types;
}

std::vector<int> codesDesMotsCles(const std::vector<std::string>& motsCles) {
    std::vector<int> codes;
    for (const std::string& motCle : motsCles) {
        if (motsClesScryfall.count(motCle) > 0) {
            codes.push_back(motsClesScryfall.at(motCle));
        }
    }
    return codes;
}

bool codeDeLaCouleur(const std::string& symbole, int& code) {
    if (couleursScryfall.count(symbole) == 0) {
        return false;
    }
    code = couleursScryfall.at(symbole);
    return true;
}

bool codeDuMotCle(const std::string& nom, int& code) {
    for (const std::pair<const std::string, int>& motCle : motsClesScryfall) {
        if (minuscules(motCle.first) == nom) {
            code = motCle.second;
            return true;
        }
    }
    return false;
}

std::string minuscules(const std::string& texte) {
    std::string resultat = texte;
    for (char& c : resultat) {
        if (c >= 'A' && c <= 'Z') {
            c = c - 'A' + 'a';
        }
    }
    return resultat;
}

std::string sansRappel(const std::string& texte) {
    std::string resultat;
    int profondeur = 0;
    for (char c : texte) {
        if (c == '(') {
            profondeur++;
        } else if (c == ')') {
            profondeur--;
        } else if (profondeur == 0) {
            resultat += c;
        }
    }
    while (!resultat.empty() && resultat.back() == ' ') {
        resultat.pop_back();
    }
    return resultat;
}

bool commencePar(const std::string& texte, const std::string& debut) {
    return texte.compare(0, debut.size(), debut) == 0;
}

bool finitPar(const std::string& texte, const std::string& fin) {
    return texte.size() >= fin.size() && texte.compare(texte.size() - fin.size(), fin.size(), fin) == 0;
}

int lireNombre(const std::string& mot) {
    static const std::vector<std::string> noms = {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten"};
    for (int i = 0; i < noms.size(); i++) {
        if (mot == noms[i]) {
            return i;
        }
    }
    if (mot == "a" || mot == "an") {
        return 1;
    }
    if (mot.empty() || !estUnNombreEcrit(mot)) {
        return -1;
    }
    return std::stoi(mot);
}

std::vector<std::string> decouper(const std::string& texte, const std::string& separateur) {
    std::vector<std::string> morceaux;
    int debut = 0;
    int position = texte.find(separateur);
    while (position >= 0) {
        morceaux.push_back(texte.substr(debut, position - debut));
        debut = position + separateur.size();
        position = texte.find(separateur, debut);
    }
    morceaux.push_back(texte.substr(debut));
    return morceaux;
}
