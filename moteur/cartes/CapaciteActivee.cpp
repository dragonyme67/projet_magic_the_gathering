#include "cartes/CapaciteActivee.hpp"

#include "ReglesREGLES.hh"
#include "cartes/LectureCouts.hpp"
#include "cartes/LectureEffets.hpp"
#include "cartes/Traduction.hpp"
#include "store/Projection.hpp"

CapaciteActivee::CapaciteActivee(CoutDActivation cout, std::vector<Effet> effets, std::vector<ExigenceDeCible> cibles, std::string texte, int ligne)
    : cout_(cout), effets_(effets), cibles_(cibles), texte_(texte), ligne_(ligne) {}

void CapaciteActivee::projeter(int objet, int numero, REGLES& store) const {
    store.capacite_activee(objet, numero, cout_.engager ? 1 : 0, cout_.sacrifier ? 1 : 0, cout_.commeUnRituel ? 1 : 0);
    for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) {
        if (cout_.mana.couleurs[couleur] > 0) store.cout_capacite(objet, numero, couleur, cout_.mana.couleurs[couleur]);
    }
    store.cout_generique_capacite(objet, numero, cout_.mana.generique);
    if (cout_.energie > 0) store.cout_energie_capacite(objet, numero, cout_.energie);
    if (cout_.vie > 0) store.cout_en_vie(objet, numero, cout_.vie);
    if (cout_.exiler) store.cout_exil(objet, numero);
    if (cout_.defausserLaMain) store.cout_main(objet, numero);
    if (cout_.zone != zone_champ_de_bataille) store.capacite_depuis(objet, numero, cout_.zone);
    if (cout_.condition != condition_toujours) store.condition_capacite(objet, numero, cout_.condition, cout_.nombreDeCondition);
    projeterCouts(objet, numero, cout_.aChoisir, store);
    projeterExigences(objet, numero, cibles_, store);
    projeterEffets(objet, numero, effets_, store);
}

const Cout& CapaciteActivee::cout() const {
    return cout_.mana;
}

int CapaciteActivee::energie() const {
    return cout_.energie;
}

const std::vector<ExigenceDeCible>& CapaciteActivee::cibles() const {
    return cibles_;
}

const std::string& CapaciteActivee::texte() const {
    return texte_;
}

int CapaciteActivee::ligne() const {
    return ligne_;
}

// « activate only as a sorcery. », « activate only if you control two or more artifacts. »
static void lireRestrictions(std::string& effet, CoutDActivation& cout) {
    const std::string rituel = " activate only as a sorcery.";
    const std::string debut = " activate only if you control ";
    const std::string fin = " or more artifacts.";
    if (finitPar(effet, rituel)) {
        cout.commeUnRituel = true;
        effet = effet.substr(0, effet.size() - rituel.size());
    }
    const int position = effet.find(debut);
    if (position > 0 && finitPar(effet, fin)) {
        cout.condition = condition_artefact;
        cout.nombreDeCondition = lireNombre(effet.substr(position + debut.size(), effet.size() - position - debut.size() - fin.size()));
        effet = effet.substr(0, position);
    }
}

std::shared_ptr<const CapaciteActivee> lireCapaciteActivee(const std::string& ligne, const std::string& nom, int rang) {
    const int deuxPoints = ligne.find(": ");
    CoutDActivation cout;
    if (deuxPoints <= 0 || !lireCoutDActivation(ligne.substr(0, deuxPoints), nom, cout)) {
        return nullptr;
    }
    std::string effet = normaliser(ligne.substr(deuxPoints + 2), nom);
    lireRestrictions(effet, cout);
    if (effet.find("return this card from your graveyard") != std::string::npos) {
        cout.zone = zone_cimetiere;         // 113.6m
    }
    std::vector<Effet> effets;
    std::vector<ExigenceDeCible> cibles;
    if (!lireEffets(effet, effets, cibles) || effets.empty()) {
        return nullptr;
    }
    return std::make_shared<const CapaciteActivee>(cout, effets, cibles, ligne, rang);
}

std::vector<std::shared_ptr<const CapaciteActivee>> lireCapacitesAuChoix(const std::string& ligne, const std::string& nom) {
    const std::string motsCles = "gains your choice of ";
    const std::string bonus = " gets ";
    const std::string fin = " until end of turn.";
    std::vector<std::shared_ptr<const CapaciteActivee>> capacites;
    std::string debut;
    std::string liste;
    const int choixDeMotCle = ligne.find(motsCles);
    const int choixDeBonus = ligne.find(bonus);
    if (!finitPar(ligne, fin) || ligne.find(" or ") == std::string::npos || ligne.find(": ") == std::string::npos) {
        return capacites;
    }
    if (choixDeMotCle > 0) {
        debut = ligne.substr(0, choixDeMotCle) + "gains ";
        liste = ligne.substr(choixDeMotCle + motsCles.size());
    } else if (choixDeBonus > 0) {
        debut = ligne.substr(0, choixDeBonus + bonus.size());
        liste = ligne.substr(choixDeBonus + bonus.size());
    } else {
        return capacites;
    }
    liste = liste.substr(0, liste.size() - fin.size());
    for (const std::string& virgule : decouper(liste, ", ")) {
        for (const std::string& choix : decouper(commencePar(virgule, "or ") ? virgule.substr(3) : virgule, " or ")) {
            // ligne -1 : texte propre à chaque choix, au lieu de la ligne imprimée
            std::shared_ptr<const CapaciteActivee> capacite = lireCapaciteActivee(debut + choix + fin, nom, -1);
            if (capacite == nullptr) {
                return {};
            }
            capacites.push_back(capacite);
        }
    }
    return capacites;
}
