#include "cartes/CapaciteDeclenchee.hpp"

#include "ReglesREGLES.hh"
#include "cartes/LectureEffets.hpp"
#include "cartes/Cout.hpp"
#include "cartes/Traduction.hpp"
#include "codes/Declencheurs.hpp"
#include "codes/GenresDEffets.hpp"
#include "codes/Sujets.hpp"
#include "store/Projection.hpp"

CapaciteDeclenchee::CapaciteDeclenchee(int genre, int quoi, std::vector<Effet> effets, std::vector<ExigenceDeCible> cibles, std::string texte,
                                       int ligne)
    : genre_(genre), quoi_(quoi), effets_(effets), cibles_(cibles), texte_(texte), ligne_(ligne) {}

void CapaciteDeclenchee::projeter(int objet, int numero, REGLES& store) const {
    store.declencheur(objet, numero, genre_, quoi_);
    projeterExigences(objet, numero, cibles_, store);
    projeterEffets(objet, numero, effets_, store);
}

const std::string& CapaciteDeclenchee::texte() const {
    return texte_;
}

int CapaciteDeclenchee::ligne() const {
    return ligne_;
}

struct Condition {
    const char* texte;                      // après normaliser
    int genre;
    int quoi;
};

static const Condition conditions[] = {
    {"when this enters", declencheur_arrivee, quoi_soi},
    {"whenever a creature you control enters", declencheur_arrivee, quoi_creature_a_toi},
    {"whenever this or another creature you control enters", declencheur_arrivee, quoi_creature_a_toi},
    {"whenever an artifact you control enters", declencheur_arrivee, quoi_artefact_a_toi},
    {"landfall \xe2\x80\x94 whenever a land you control enters", declencheur_arrivee, quoi_terrain_a_toi},
    {"whenever this attacks", declencheur_attaque, quoi_soi},
    {"when this dies", declencheur_meurt, quoi_soi},
    {"whenever another creature dies", declencheur_meurt, quoi_autre_creature},
    {"at the beginning of your upkeep", declencheur_entretien, quoi_soi},
    {"whenever you cast an instant or sorcery spell", declencheur_lancer, quoi_soi},
    {"whenever this deals combat damage to a player", declencheur_degats_joueur, quoi_soi},
};

std::shared_ptr<const CapaciteDeclenchee> lireCapaciteDeclenchee(const std::string& ligne, const std::string& nom, int rang) {
    std::string lue = normaliser(ligne, nom);
    int virgule = lue.find(", ");
    if (virgule <= 0) {
        return nullptr;
    }
    std::string condition = lue.substr(0, virgule);
    for (const Condition& connue : conditions) {
        if (condition != connue.texte) {
            continue;
        }
        std::vector<Effet> effets;
        std::vector<ExigenceDeCible> cibles;
        if (!lireEffets(lue.substr(virgule + 2), effets, cibles) || effets.empty() || cibles.size() > 1) {
            return nullptr;
        }
        return std::make_shared<const CapaciteDeclenchee>(connue.genre, connue.quoi, effets, cibles, ligne, rang);
    }
    return nullptr;
}

std::shared_ptr<const CapaciteDeclenchee> lireFabrication(const std::string& ligne, int rang) {
    const std::string debut = "Fabricate ";
    if (!commencePar(ligne, debut) || !estUnNombre(ligne.substr(debut.size()))) {
        return nullptr;
    }
    Effet effet;
    effet.genre = effet_fabrication;
    effet.sujet = sujet_source;
    effet.quantite = std::stoi(ligne.substr(debut.size()));
    return std::make_shared<const CapaciteDeclenchee>(declencheur_arrivee, quoi_soi, std::vector<Effet>{effet}, std::vector<ExigenceDeCible>{}, ligne, rang);
}
