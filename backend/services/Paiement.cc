#include "Paiement.h"

#include <set>

#include "actions/ActiverMana.hpp"
#include "actions/LancerSort.hpp"
#include "cartes/CapaciteMana.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"

// -1 : refusé pour une autre raison que le mana
static int manqueDuSort(const Partie& partie, int joueur, int objet, int x, int mode, const std::vector<Cible>& cibles) {
    Resultat essai = partie.essayer(joueur, LancerSort(objet, x, mode, {}, cibles));
    if (essai.accepte) return 0;
    return essai.refus == refus_mana_insuffisant ? essai.valeurDuRefus : -1;
}

static bool estUnTerrain(const Carte& carte) {
    for (int type : carte.types) {
        if (type == type_terrain) return true;
    }
    return false;
}

static std::vector<int> couleursProduites(const Carte& carte) {
    std::vector<int> couleurs;
    for (const std::shared_ptr<const Capacite>& capacite : carte.capacites) {
        const CapaciteMana* mana = dynamic_cast<const CapaciteMana*>(capacite.get());
        if (mana) couleurs.insert(couleurs.end(), mana->couleurs().begin(), mana->couleurs().end());
    }
    return couleurs;
}

std::vector<Engagement> terrainsAEngager(const Partie& partie, int joueur, int objet, int x, int mode, const std::vector<Cible>& cibles, int& manque) {
    std::vector<Engagement> engagements;
    manque = manqueDuSort(partie, joueur, objet, x, mode, cibles);
    if (manque <= 0) {
        manque = 0;
        return engagements;
    }
    Partie simulation = partie;
    while (manque > 0) {
        Engagement meilleur;
        int meilleurManque = manque;
        int meilleurNombreDeCouleurs = 0;
        // terrains aux mêmes couleurs : un seul essai
        std::set<std::vector<int>> dejaEssayes;
        for (int id : simulation.etat().dans(joueur, zone_champ_de_bataille)) {
            const Objet& terrain = simulation.etat().objets[id];
            std::vector<int> couleurs = couleursProduites(*terrain.carte);
            if (terrain.engage || !estUnTerrain(*terrain.carte) || couleurs.empty() || !dejaEssayes.insert(couleurs).second) continue;
            for (int couleur : couleurs) {
                Partie essai = simulation;
                if (!essai.appliquer(joueur, ActiverMana(id, couleur)).accepte) continue;
                int reste = manqueDuSort(essai, joueur, objet, x, mode, cibles);
                bool mieux = reste < meilleurManque || (reste == meilleurManque && reste < manque && couleurs.size() < meilleurNombreDeCouleurs);
                if (reste >= 0 && mieux) {
                    meilleur = Engagement{id, couleur};
                    meilleurManque = reste;
                    meilleurNombreDeCouleurs = couleurs.size();
                }
            }
        }
        if (meilleurManque == manque) break;
        simulation.appliquer(joueur, ActiverMana(meilleur.objet, meilleur.couleur));
        engagements.push_back(meilleur);
        manque = meilleurManque;
    }
    return engagements;
}
