#include "magic/ArbitreChr.hpp"

#include "Tools.hpp"
#include "ReglesARBITRE.hh"

namespace magic {

struct ArbitreChr::Impl {
    ::Verdict verdict;  // celui de Tools.hpp
    chr::Shared_obj<ARBITRE> espace;
};

ArbitreChr::ArbitreChr() : impl_(std::make_unique<Impl>()) {}
ArbitreChr::~ArbitreChr() = default;

Verdict ArbitreChr::valider(const Etat& etat, JoueurId joueur, const Action& action) const {
    if (!impl_->espace) {
        impl_->espace = ARBITRE::create(etat, impl_->verdict);
    }
    impl_->verdict.regle.clear();
    impl_->espace->demande(static_cast<int>(joueur), static_cast<int>(action.type), action.objet, static_cast<int>(action.mana));
    Verdict verdict;
    verdict.regle = impl_->verdict.regle;
    return verdict;
}

}
