#include "cartes/CapaciteStatique.hpp"

#include "ReglesREGLES.hh"
#include "cartes/LectureEffets.hpp"
#include "cartes/Traduction.hpp"
#include "codes/Conditions.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Statiques.hpp"
#include "codes/Types.hpp"

CapaciteStatique::CapaciteStatique(int qui, std::vector<int> types, int condition, int force, int endurance, std::vector<int> motsCles)
    : qui_(qui), types_(types), condition_(condition), force_(force), endurance_(endurance), motsCles_(motsCles) {}

void CapaciteStatique::projeter(int objet, int numero, REGLES& store) const {
    store.capacite_passive(objet, numero, qui_, condition_);
    for (int type : types_) store.capacite_passive_type(objet, numero, type);
    if (force_ != 0 || endurance_ != 0) store.capacite_passive_bonus(objet, numero, force_, endurance_);
    for (int motCle : motsCles_) store.capacite_passive_mot_cle(objet, numero, motCle);
}

// « servos and thopters », « artifacts »
static bool lireTypes(const std::string& texte, std::vector<int>& types) {
    for (const std::string& nom : decouper(texte, " and ")) {
        if (nom == "servos") types.push_back(type_servo);
        else if (nom == "thopters") types.push_back(type_thopter);
        else if (nom == "artifacts" || nom == "artifact creatures") types.push_back(type_artefact);
        else if (nom == "dwarves") types.push_back(type_nain);
        else if (nom == "each vehicle") types.push_back(type_vehicule);
        else return false;
    }
    return !types.empty();
}

static bool lireSujet(const std::string& texte, int& qui, std::vector<int>& types) {
    const std::string fin = " you control";
    if (texte == "this") {
        qui = qui_soi;
    } else if (texte == "other creatures you control") {
        qui = qui_autres_creatures_a_toi;
    } else if (texte == "equipped creature" || texte == "enchanted creature" || texte == "enchanted permanent") {
        qui = qui_attache;
    } else if (texte == "creatures you control") {
        qui = qui_creatures_a_toi;
    } else if (commencePar(texte, "other ") && finitPar(texte, fin) && lireTypes(texte.substr(6, texte.size() - 6 - fin.size()), types)) {
        qui = qui_autres_creatures_de_type;
    } else if (finitPar(texte, fin) && lireTypes(texte.substr(0, texte.size() - fin.size()), types)) {
        qui = qui_types_a_toi;
    } else {
        return false;
    }
    return true;
}

// « hexproof », « vigilance and trample »
static bool lireMotsCles(const std::string& texte, std::vector<int>& motsCles) {
    for (const std::string& nom : decouper(texte, " and ")) {
        int code = 0;
        if (!codeDuMotCle(nom, code)) return false;
        motsCles.push_back(code);
    }
    return true;
}

// « this can't block » : mot-clé interne, sans nom anglais
static std::shared_ptr<const CapaciteStatique> lireInterdiction(const std::string& texte) {
    static const std::vector<std::pair<std::string, std::vector<int>>> interdictions = {
        {" can't attack", {mot_cle_ne_peut_pas_attaquer}},
        {" can't attack alone", {mot_cle_n_attaque_pas_seul}},
        {" can't block", {mot_cle_ne_peut_pas_bloquer}},
        {" can't attack, block, or crew vehicles", {mot_cle_ne_peut_pas_attaquer, mot_cle_ne_peut_pas_bloquer, mot_cle_ne_peut_pas_piloter}},
        {" can't be blocked by creatures with power 2 or less", {mot_cle_imblocable_par_les_faibles}},
        {" can block only creatures with flying", {mot_cle_ne_bloque_que_le_vol}},
        {" doesn't untap during its controller's untap step", {mot_cle_ne_se_degage_pas}},
    };
    for (const std::pair<std::string, std::vector<int>>& interdiction : interdictions) {
        int qui = qui_soi;
        std::vector<int> types;
        if (finitPar(texte, interdiction.first) && lireSujet(texte.substr(0, texte.size() - interdiction.first.size()), qui, types)) {
            return std::make_shared<const CapaciteStatique>(qui, types, condition_toujours, 0, 0, interdiction.second);
        }
    }
    return nullptr;
}

std::shared_ptr<const CapaciteStatique> lireCapaciteStatique(const std::string& ligne) {
    std::string texte = ligne;
    while (!texte.empty() && (texte.back() == '.' || texte.back() == ' ')) texte.pop_back();
    int condition = condition_toujours;
    const std::string debut = "as long as you control an artifact, ";
    const std::string fin = " as long as you control an artifact";
    if (commencePar(texte, debut)) {
        condition = condition_artefact;
        texte = texte.substr(debut.size());
    } else if (finitPar(texte, fin)) {
        condition = condition_artefact;
        texte = texte.substr(0, texte.size() - fin.size());
    }
    const std::string siCreature = " as long as it's a creature";
    if (finitPar(texte, siCreature)) {
        condition = condition_creature;
        texte = texte.substr(0, texte.size() - siCreature.size());
    }
    if (std::shared_ptr<const CapaciteStatique> interdiction = lireInterdiction(texte)) {
        return interdiction;
    }
    const std::vector<std::string> verbes = {" gets ", " get ", " has ", " have "};
    for (const std::string& verbe : verbes) {
        int position = texte.find(verbe);
        if (position <= 0) continue;
        int qui = qui_soi;
        std::vector<int> types;
        if (!lireSujet(texte.substr(0, position), qui, types)) return nullptr;
        std::string reste = texte.substr(position + verbe.size());
        Effet bonus;
        std::vector<int> motsCles;
        if (verbe == " has " || verbe == " have ") {
            if (!lireMotsCles(reste, motsCles)) return nullptr;
        } else {
            int et = reste.find(" and ");
            std::string partieBonus = et < 0 ? reste : reste.substr(0, et);
            if (!lireBonus(partieBonus, bonus)) return nullptr;
            if (et >= 0) {
                std::string suite = reste.substr(et + 5);
                if (commencePar(suite, "has ")) suite = suite.substr(4);
                else if (commencePar(suite, "have ")) suite = suite.substr(5);
                else return nullptr;
                if (!lireMotsCles(suite, motsCles)) return nullptr;
            }
        }
        return std::make_shared<const CapaciteStatique>(qui, types, condition, bonus.force, bonus.endurance, motsCles);
    }
    return nullptr;
}
