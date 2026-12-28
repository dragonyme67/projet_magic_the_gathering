#include "cartes/CapaciteDeclenchee.hpp"

#include "ReglesREGLES.hh"
#include "cartes/LectureEffets.hpp"
#include "cartes/Cout.hpp"
#include "cartes/Traduction.hpp"
#include "codes/Declencheurs.hpp"
#include "codes/GenresDEffets.hpp"
#include "codes/Sujets.hpp"
#include "store/Projection.hpp"

CapaciteDeclenchee::CapaciteDeclenchee(Declenchement declenchement, std::vector<Effet> effets, std::vector<ExigenceDeCible> cibles, std::string texte, int ligne)
    : declenchement_(declenchement), effets_(effets), cibles_(cibles), texte_(texte), ligne_(ligne) {}

void CapaciteDeclenchee::projeter(int objet, int numero, REGLES& store) const {
    for (const Declencheur& declencheur : declenchement_.declencheurs) {
        store.declencheur(objet, numero, declencheur.genre, declencheur.quoi);
    }
    if (declenchement_.condition != condition_toujours) {
        store.condition_capacite(objet, numero, declenchement_.condition, declenchement_.nombreDeCondition);
    }
    if (declenchement_.zone != zone_champ_de_bataille) {
        store.capacite_depuis(objet, numero, declenchement_.zone);
    }
    projeterExigences(objet, numero, cibles_, store);
    projeterEffets(objet, numero, effets_, store);
}

const std::string& CapaciteDeclenchee::texte() const {
    return texte_;
}

int CapaciteDeclenchee::ligne() const {
    return ligne_;
}

std::shared_ptr<const CapaciteDeclenchee> CapaciteDeclenchee::depuisLaZoneDeCommandement() const {
    Declenchement ailleurs = declenchement_;
    ailleurs.zone = zone_commandement;
    return std::make_shared<const CapaciteDeclenchee>(ailleurs, effets_, cibles_, texte_, ligne_);
}

struct EvenementLu {
    const char* texte;
    std::vector<Declencheur> declencheurs;
};

static const EvenementLu evenements[] = {
    {"when this enters", {{declencheur_arrivee, quoi_soi}}},
    {"whenever a creature you control enters", {{declencheur_arrivee, quoi_creature_a_toi}}},
    {"whenever this or another creature you control enters", {{declencheur_arrivee, quoi_creature_a_toi}}},
    {"whenever a creature an opponent controls enters", {{declencheur_arrivee, quoi_creature_adverse}}},
    {"whenever an artifact you control enters", {{declencheur_arrivee, quoi_artefact_a_toi}}},
    {"whenever an artificer you control enters", {{declencheur_arrivee, quoi_artificier_a_toi}}},
    {"whenever an artifact or artificer you control enters", {{declencheur_arrivee, quoi_artefact_ou_artificier_a_toi}}},
    {"landfall \xe2\x80\x94 whenever a land you control enters", {{declencheur_arrivee, quoi_terrain_a_toi}}},
    {"whenever a land you control enters", {{declencheur_arrivee, quoi_terrain_a_toi}}},
    {"whenever this enters or attacks", {{declencheur_arrivee, quoi_soi}, {declencheur_attaque, quoi_soi}}},
    {"whenever this attacks", {{declencheur_attaque, quoi_soi}}},
    {"whenever this attacks or blocks", {{declencheur_attaque, quoi_soi}, {declencheur_bloque, quoi_soi}}},
    {"when this dies", {{declencheur_meurt, quoi_soi}}},
    {"whenever another creature dies", {{declencheur_meurt, quoi_autre_creature}}},
    {"whenever another creature you control leaves the battlefield", {{declencheur_quitte, quoi_autre_creature_a_toi}}},
    {"whenever an artifact you control is put into a graveyard from the battlefield", {{declencheur_au_cimetiere, quoi_artefact_a_toi}}},
    {"whenever a permanent you control is put into a graveyard", {{declencheur_au_cimetiere, quoi_toi}}},
    {"at the beginning of your upkeep", {{declencheur_entretien, quoi_toi}}},
    {"at the beginning of each player's upkeep", {{declencheur_entretien, quoi_tous}}},
    {"at the beginning of your draw step", {{declencheur_pioche, quoi_toi}}},
    {"at the beginning of combat on your turn", {{declencheur_debut_combat, quoi_toi}}},
    {"at the beginning of your end step", {{declencheur_fin, quoi_toi}}},
    {"at the beginning of each end step", {{declencheur_fin, quoi_tous}}},
    {"whenever you cast an instant or sorcery spell", {{declencheur_lancer, quoi_ephemere_ou_rituel}}},
    {"whenever you cast a spell", {{declencheur_lancer, quoi_toi}}},
    {"whenever you cast your first spell each turn", {{declencheur_lancer, quoi_premier_sort}}},
    {"whenever an opponent casts a spell", {{declencheur_lancer, quoi_adversaire}}},
    {"whenever an opponent casts a noncreature spell", {{declencheur_lancer, quoi_non_creature_adverse}}},
    {"whenever this deals combat damage to a player", {{declencheur_degats_joueur, quoi_soi}}},
    {"whenever this becomes tapped", {{declencheur_engage, quoi_soi}}},
    {"whenever this becomes untapped", {{declencheur_degage, quoi_soi}}},
    {"whenever this crews a vehicle", {{declencheur_pilote, quoi_soi}}},
    {"whenever you get one or more {e}", {{declencheur_energie, quoi_toi}}},
    {"whenever one or more +1/+1 counters are put on a permanent you control", {{declencheur_compteurs, quoi_toi}}},
    {"whenever you discard a card", {{declencheur_defausse, quoi_toi}}},
};

struct ConditionDeDeclenchement {
    const char* texte;
    int condition;
    int nombre;
};

static const ConditionDeDeclenchement conditions[] = {
    {"if you control an artifact, ", condition_artefact, 1},
    {"if you control three or more artifacts, ", condition_artefact, 3},
    {"if you control the artifact with the greatest mana value or tied for the greatest mana value, ", condition_plus_grand_artefact, 0},
    {"if a +1/+1 counter was put on a permanent under your control this turn, ", condition_marqueur_pose, 0},
    {"if that player has no cards in hand, ", condition_main_vide, 0},
};

std::shared_ptr<const CapaciteDeclenchee> lireCapaciteDeclenchee(const std::string& ligne, const std::string& nom, int rang) {
    std::string lue = normaliser(ligne, nom);
    int virgule = lue.find(", ");
    if (virgule <= 0) {
        return nullptr;
    }
    const std::string evenement = lue.substr(0, virgule);
    std::string suite = lue.substr(virgule + 2);
    for (const EvenementLu& connu : evenements) {
        if (evenement != connu.texte) {
            continue;
        }
        Declenchement declenchement;
        declenchement.declencheurs = connu.declencheurs;
        for (const ConditionDeDeclenchement& condition : conditions) {
            if (commencePar(suite, condition.texte)) {
                declenchement.condition = condition.condition;
                declenchement.nombreDeCondition = condition.nombre;
                suite = suite.substr(std::string(condition.texte).size());
                break;
            }
        }
        if (suite.find("return this card from your graveyard") != std::string::npos) {
            declenchement.zone = zone_cimetiere;        // 113.6m
        }
        std::vector<Effet> effets;
        std::vector<ExigenceDeCible> cibles;
        if (!lireEffets(suite, effets, cibles) || effets.empty() || cibles.size() > 1) {
            return nullptr;
        }
        return std::make_shared<const CapaciteDeclenchee>(declenchement, effets, cibles, ligne, rang);
    }
    return nullptr;
}

std::shared_ptr<const CapaciteDeclenchee> lireEmbleme(const std::string& ligne, int rang) {
    const int debut = ligne.find('"');
    const int fin = ligne.rfind('"');
    if (debut < 0 || fin <= debut || ligne.find("You get an emblem with") == std::string::npos) {
        return nullptr;
    }
    // « this emblem » : la source, comme le nom de la carte
    const std::string texte = ligne.substr(debut + 1, fin - debut - 1);
    std::shared_ptr<const CapaciteDeclenchee> lue = lireCapaciteDeclenchee(texte, "this emblem", rang);
    if (lue == nullptr) {
        return nullptr;
    }
    return lue->depuisLaZoneDeCommandement();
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
    return std::make_shared<const CapaciteDeclenchee>(Declenchement{{{declencheur_arrivee, quoi_soi}}}, std::vector<Effet>{effet}, std::vector<ExigenceDeCible>{}, ligne, rang);
}
