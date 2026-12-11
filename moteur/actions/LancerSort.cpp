#include "actions/LancerSort.hpp"

#include "ReglesREGLES.hh"
#include "codes/Couleurs.hpp"

LancerSort::LancerSort(int objet, int x, int mode, std::vector<int> paiement, std::vector<Cible> cibles)
    : objet_(objet), x_(x), mode_(mode), paiement_(paiement), cibles_(cibles) {}

// une ligne par couleur, 0 si absente : couleur oubliée ne passe pas pour payée
void LancerSort::demander(int joueur, REGLES& store) const {
    if (!paiement_.empty()) {
        for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) {
            store.paiement_choisi(joueur, couleur, couleur < paiement_.size() ? paiement_[couleur] : 0);
        }
    }
    for (int rang = 0; rang < cibles_.size(); rang++) {
        store.demande_cible(joueur, rang, cibles_[rang].joueur ? 1 : 0, cibles_[rang].id);
    }
    store.demande_lancer_sort(joueur, objet_, x_, mode_);
}
