#pragma once

#include <map>
#include <string>
#include <vector>

#include "magic/Action.hpp"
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
    std::string auteur = "moteur";  // « arbitre » pendant que l'arbitre écrit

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
    // `regle` : pourquoi la vie change (« lien_de_vie »…) ; `source` s'il y en a une
    int changerVie(JoueurId cible, int delta, const std::string& regle = "changer_vie", ObjetId source = kAucunObjet);
    // dégâts à un joueur, une créature ou un planeswalker ; renvoie l'événement
    int infligerDegats(ObjetId source, const Cible& cible, int montant, bool combat);
    int retirerDegats();
    int declarerAttaquants(JoueurId joueur, const std::vector<Lien>& liens);
    int declarerBloqueurs(JoueurId joueur, const std::vector<Lien>& liens);
    int repartirDegats(JoueurId joueur, ObjetId attaquant, const std::vector<int>& quantites);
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
    // `regle` : perte_vie, perte_pioche, abandon…
    int perdre(JoueurId joueur, const std::string& regle);
    // `gagnant` = -1 : partie nulle
    int terminerPartie(JoueurId gagnant);
    int mettreAuFond(JoueurId joueur, ObjetId objet);
    int gagnerEnergie(JoueurId joueur, int quantite, ObjetId source);
    // une capacité déclenchée attend sa mise sur la pile
    int declencher(ObjetId source, int capacite, JoueurId controleur);
    // met le déclencheur numéro `rang` de la liste d'attente sur la pile
    int empilerDeclencheur(int rang);
    // capacité activée : racine, engagement, paiement et mise sur la pile
    int activerCapacite(JoueurId joueur, ObjetId source, int capacite);
    int empilerCapacite(JoueurId joueur, ObjetId source, int capacite, const std::vector<Cible>& cibles);
    int ajouterEffet(const EffetContinu& effet);
    int retirerEffetsDeFinDeTour();
    int effetNonImplemente(ObjetId source, JoueurId controleur);
    // `nom` : « +1/+1 », « -1/-1 », « loyaute » ; `quantite` négative pour en retirer
    int poserCompteur(ObjetId objet, const std::string& nom, int quantite, ObjetId source);
    // jeton « Servo », « Thopter »… sur le champ de bataille
    ObjetId creerJeton(JoueurId joueur, const std::string& nom, ObjetId source);
    int attacher(ObjetId objet, ObjetId cible);
    int detacher(ObjetId objet);
    // pilotage : les créatures s'engagent, la capacité passe sur la pile
    int piloter(JoueurId joueur, ObjetId vehicule, const std::vector<int>& equipage);
    // la main retourne dans la bibliothèque, qu'on mélange, puis on pioche une nouvelle main
    int mulligan(JoueurId joueur);
    // `fond` : cartes à remettre sous la bibliothèque
    int garderMain(JoueurId joueur, int fond);
    int finEtape(JoueurId joueur);
    int entrerEtape(Etape etape);
    int sauterPioche(JoueurId joueur);
    int finDuTour(JoueurId joueur);
};

}
