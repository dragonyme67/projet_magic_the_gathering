#include "magic/ArbitreChr.hpp"

#include "Tools.hpp"
#include "ReglesARBITRE.hh"

namespace magic {

namespace {

std::string translate(const std::string& regle) {
    if (regle == "pas_son_tour") return "Ce n'est pas votre tour.";
    if (regle == "pioche_manuelle") return "La pioche se fait au début du tour.";
    if (regle == "terrain_hors_phase") return "On ne joue un terrain qu'en phase principale.";
    if (regle == "terrain_pas_en_main") return "Ce terrain n'est pas dans votre main.";
    if (regle == "terrain_pas_un_terrain") return "Cette carte n'est pas un terrain.";
    if (regle == "terrain_deja_joue") return "Vous avez déjà joué un terrain ce tour-ci.";
    if (regle == "terrain_pas_en_jeu") return "Ce terrain n'est pas sur votre champ de bataille.";
    if (regle == "terrain_deja_engage") return "Ce terrain est déjà engagé.";
    if (regle == "mana_a_choisir") return "Ce terrain produit plusieurs couleurs : choisissez-en une.";
    if (regle == "mana_impossible") return "Ce terrain ne produit pas ce mana.";
    return "Action refusée (règle " + regle + ").";
}


}

struct ArbitreChr::Impl {
    Verdict verdict;
    chr::Shared_obj<ARBITRE> espace;
};

ArbitreChr::ArbitreChr() : impl_(std::make_unique<Impl>()) {}
ArbitreChr::~ArbitreChr() = default;

std::string ArbitreChr::valider(const Etat& etat, JoueurId joueur, const Action& action) const {
    if (!impl_->espace) {
        impl_->espace = ARBITRE::create(etat, impl_->verdict);
    }
    impl_->verdict.regle.clear();
    impl_->espace->demande(static_cast<int>(joueur), static_cast<int>(action.type), action.objet, static_cast<int>(action.mana));
    if (impl_->verdict.regle.empty()) return "";
    return translate(impl_->verdict.regle);
}

}
