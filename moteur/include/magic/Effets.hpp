#pragma once

#include <map>
#include <string>

#include "magic/Etat.hpp"
#include "magic/Journal.hpp"

namespace magic {

// Primitives d'écriture : chaque appel modifie l'état et note un événement dont la cause est `cause`
class Effets {
public:
    Effets(Etat& etat, Journal& journal);

    Etat& etat;
    Journal& journal;
    int cause = -1;  // événement en cours, -1 = action du joueur

    int noter(const std::string& regle, const std::map<std::string, int>& parametres, const std::string& texte);

    // kAucunObjet si la bibliothèque est vide
    ObjetId piocher(JoueurId joueur);
    int deplacer(JoueurId joueur, ObjetId objet, Zone destination);
    int jouerTerrain(JoueurId joueur, ObjetId objet);
    int engager(JoueurId joueur, ObjetId objet, bool engage);
    int produireMana(JoueurId joueur, ObjetId source, Mana mana);
    int changerVie(JoueurId cible, int delta);
    void viderReserves();
    int degager(JoueurId joueur);
    int changerPhase(JoueurId joueur, Phase vers);
    int finDuTour(JoueurId joueur);
};

}
