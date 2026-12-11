#include "actions/LancerSort.hpp"

#include "ReglesREGLES.hh"
#include "codes/Couleurs.hpp"

LancerSort::LancerSort(int objet, int x, int mode, std::vector<int> paiement)
    : objet_(objet), x_(x), mode_(mode), paiement_(paiement) {}

// une ligne par couleur, 0 si absente : couleur oubliée ne passe pas pour payée
void LancerSort::demander(int joueur, REGLES& store) const {
    if (!paiement_.empty()) {
        for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) {
            store.paiement_choisi(joueur, couleur, couleur < paiement_.size() ? paiement_[couleur] : 0);
        }
    }
    store.demande_lancer_sort(joueur, objet_, x_, mode_);
}
