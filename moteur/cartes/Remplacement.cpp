#include "cartes/Remplacement.hpp"

#include "ReglesREGLES.hh"
#include "cartes/Traduction.hpp"
#include "codes/ReglesPermanentes.hpp"
#include "codes/Remplacements.hpp"

Remplacement::Remplacement(int genre, int valeur) : genre_(genre), valeur_(valeur) {}

void Remplacement::projeter(int objet, int, REGLES& store) const {
    store.remplacement(objet, genre_, valeur_);
}

ReglePermanente::ReglePermanente(int regle, int valeur) : regle_(regle), valeur_(valeur) {}

void ReglePermanente::projeter(int objet, int, REGLES& store) const {
    store.regle_permanente(objet, regle_, valeur_);
}

std::shared_ptr<const Remplacement> lireRemplacement(const std::string& ligne) {
    if (ligne == "this enters tapped.") {
        return std::make_shared<const Remplacement>(remplacement_arrive_engage, sauf_rien);
    }
    if (ligne == "this enters tapped unless you control two or fewer other lands.") {
        return std::make_shared<const Remplacement>(remplacement_arrive_engage, sauf_peu_de_terrains);
    }
    if (ligne == "creatures your opponents control enter tapped.") {
        return std::make_shared<const Remplacement>(remplacement_creatures_adverses_engagees, sauf_rien);
    }
    if (ligne == "this enters with seven hour counters on it.") {
        return std::make_shared<const Remplacement>(remplacement_marqueurs_heure, 7);
    }
    return nullptr;
}

std::shared_ptr<const ReglePermanente> lireReglePermanente(const std::string& ligne) {
    if (ligne == "affinity for artifacts") {
        return std::make_shared<const ReglePermanente>(regle_affinite_artefacts, 1);
    }
    if (ligne == "this spell costs {x} less to cast, where x is the total mana value of noncreature artifacts you control.") {
        return std::make_shared<const ReglePermanente>(regle_cout_selon_artefacts_non_creatures, 1);
    }
    if (ligne == "artifact spells you cast cost {1} less to cast.") {
        return std::make_shared<const ReglePermanente>(regle_artefacts_moins_chers, 1);
    }
    if (ligne == "each player may play an additional land on each of their turns.") {
        return std::make_shared<const ReglePermanente>(regle_terrain_de_plus, 1);
    }
    return nullptr;
}
