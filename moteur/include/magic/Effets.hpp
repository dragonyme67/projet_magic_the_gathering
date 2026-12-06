#pragma once

#include <map>
#include <string>
#include <vector>

#include "magic/Arbitre.hpp"
#include "magic/Etat.hpp"
#include "magic/Journal.hpp"

namespace magic {

// Primitives d'écriture : chaque appel modifie l'état et note un événement dont la cause est `cause`
class Effets {
public:
    Effets(Etat& etat, Journal& journal, Arbitre* arbitre = nullptr);

    Etat& etat;
    Journal& journal;
    Arbitre* arbitre;  // consulté pour résoudre la pile
    int cause = -1;    // événement en cours, -1 = action du joueur

    // le texte et le numéro de règle viennent de l'Explicateur
    int noter(const std::string& type, const std::string& regle, const std::map<std::string, int>& parametres, const std::string& source);
    // événement du moteur : type et règle identiques
    int noter(const std::string& regle, const std::map<std::string, int>& parametres);

    // règles des événements que les primitives écrivent
    static std::vector<std::string> regles();

    // kAucunObjet si la bibliothèque est vide
    ObjetId piocher(JoueurId joueur);
    // `regle` : pourquoi la carte change de zone (« defausser »…)
    int deplacer(JoueurId joueur, ObjetId objet, Zone destination, const std::string& regle = "deplacer");
    int jouerTerrain(JoueurId joueur, ObjetId objet);
    int engager(JoueurId joueur, ObjetId objet, bool engage);
    int produireMana(JoueurId joueur, ObjetId source, Mana mana);
    int changerVie(JoueurId cible, int delta);
    void viderReserves();
    int degager(JoueurId joueur);
    int passerPriorite(JoueurId joueur);
    // le sort va sur la pile ; son contrôleur reçoit la priorité
    int empiler(JoueurId joueur, ObjetId objet, int x = 0, const std::vector<Cible>& cibles = std::vector<Cible>(), int mode = 0);
    int cibler(JoueurId joueur, ObjetId source, const Cible& cible);
    // annonce d'un sort : événement racine des mouvements et paiements qui suivent
    int lancerSort(JoueurId joueur, ObjetId objet, int x);
    int payerMana(JoueurId joueur, ObjetId objet, const std::vector<int>& depense);
    int payerEnergie(JoueurId joueur, ObjetId objet, int quantite);
    // l'arbitre en résout l'effet, puis la carte va dans sa zone
    int resoudreSommet();
    // le joueur doit répondre par Choisir avant que la partie continue
    int demanderChoix(GenreChoix genre, JoueurId joueur, const std::vector<int>& options, int min, int max, ObjetId source);
    int choixFait(const ChoixEnAttente& choix);
    int surveiller(JoueurId joueur, int nombre);
    int mettreAuFond(JoueurId joueur, ObjetId objet);
    int finEtape(JoueurId joueur);
    int entrerEtape(Etape etape);
    int sauterPioche(JoueurId joueur);
    int finDuTour(JoueurId joueur);
};

}
