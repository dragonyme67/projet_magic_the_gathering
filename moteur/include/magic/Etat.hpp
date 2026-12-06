#pragma once

#include <array>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "magic/Carte.hpp"

namespace magic {

using JoueurId = int;  // indice dans Etat::joueurs
using ObjetId = int;   // indice dans Etat::objets

const ObjetId kAucunObjet = -1;

enum class Phase { Debut, Principale1, Combat, Principale2, Fin };
enum class Etape {
    Degagement, Entretien, Pioche,
    Principale1,
    DebutCombat, Attaquants, Bloqueurs, DegatsInitiative, Degats, FinCombat,
    Principale2,
    Fin, Nettoyage
};
enum class Zone { Bibliotheque, Main, ChampDeBataille, Cimetiere, Exil, Pile, Disparu, Nombre };
constexpr int kNbZones = static_cast<int>(Zone::Nombre);
const char* nomZone(Zone zone);
const char* nomPhase(Phase phase);
const char* nomEtape(Etape etape);
Phase phaseDe(Etape etape);

// Exemplaire d'une carte en jeu
struct Objet {
    ObjetId id = 0;
    std::shared_ptr<const Carte> carte;
    JoueurId proprietaire = 0;
    JoueurId controleur = 0;
    Zone zone = Zone::Bibliotheque;
    bool engage = false;
    int entreEnJeuAuTour = 0;  // tour où il est arrivé sur le champ de bataille
    bool jeton = false;        // disparaît s'il quitte le champ de bataille
    ObjetId attacheA = kAucunObjet;  // aura ou équipement
    int activeAuTour = 0;      // dernier tour où sa capacité de loyauté a été activée
    int degats = 0;            // dégâts marqués, retirés au nettoyage
    std::vector<ObjetId> sourcesDeDegats;  // qui les a infligés
    std::map<std::string, int> compteurs;  // « +1/+1 », « -1/-1 », « loyaute »
};

// Joueur ou objet visé par un sort ou une capacité
struct Cible {
    bool joueur = false;  // vrai : `id` est un JoueurId, sinon un ObjetId
    int id = 0;

    static Cible deJoueur(JoueurId id) {
        Cible c;
        c.joueur = true;
        c.id = id;
        return c;
    }
    static Cible deObjet(ObjetId id) {
        Cible c;
        c.id = id;
        return c;
    }
};

// Modification de caractéristiques qui dure (« jusqu'à la fin du tour », « tant que la source est en jeu »)
enum class PorteeEffet { Objet, ObjetAttache, AutresCreaturesDuControleur, ToutesLesCreatures };
enum class DureeEffet { FinDuTour, TantQueSource, Permanent };
enum class GenreEffet { Statistiques, MotCle, Type };

struct EffetContinu {
    int id = 0;
    ObjetId source = kAucunObjet;
    ObjetId cible = kAucunObjet;  // portée Objet
    PorteeEffet portee = PorteeEffet::Objet;
    DureeEffet duree = DureeEffet::FinDuTour;
    GenreEffet genre = GenreEffet::Statistiques;
    int force = 0;
    int endurance = 0;
    std::string valeur;  // mot-clé ou type ajouté
    int horodatage = 0;
};

// Capacité déclenchée qui attend d'être mise sur la pile
struct Declencheur {
    ObjetId source = kAucunObjet;
    int capacite = 0;  // rang dans lireCapacites
    JoueurId controleur = 0;
    int cause = -1;
};

enum class GenreElement { Sort, CapaciteActivee, CapaciteDeclenchee };

// Sort (source = la carte) ou capacité (source = le permanent qui la porte)
struct ElementPile {
    GenreElement genre = GenreElement::Sort;
    ObjetId source = kAucunObjet;
    JoueurId controleur = 0;
    int cause = -1;  // événement qui l'a mis sur la pile
    int capacite = -1;  // capacité (rang dans lireCapacites) ; -1 pour un sort
    int x = 0;       // valeur choisie pour {X}
    int mode = 0;
    std::vector<Cible> cibles;
};

struct Attaque {
    ObjetId attaquant = kAucunObjet;
    Cible cible;  // joueur ou planeswalker attaqué
    std::vector<ObjetId> bloqueurs;  // dans l'ordre de déclaration
    std::vector<int> repartition;    // dégâts voulus : un nombre par bloqueur puis le surplus piétiné ; vide = automatique
};

enum class GenreChoix { Defausse, Surveillance, OuiNon, Mode, Ordre, Legende, Fond };

// Décision d'un joueur sans laquelle la partie ne peut pas continuer ; `options` = identifiants permis
struct ChoixEnAttente {
    bool actif = false;
    GenreChoix genre = GenreChoix::Defausse;
    JoueurId joueur = 0;
    std::vector<int> options;
    int min = 0;
    int max = 0;
    ObjetId source = kAucunObjet;
    int cause = -1;  // événement qui a demandé le choix
    ElementPile element;  // sort ou capacité en cours de résolution (réponse oui/non)
};

// Avant le premier tour : chaque joueur, le premier d'abord, garde sa main ou fait un mulligan (Londres)
struct MiseEnPlace {
    bool active = false;
    JoueurId decideur = 0;
    int decisions = 0;  // joueurs qui ont déjà gardé leur main
    std::vector<int> mulligans;  // par joueur
    int mainInitiale = 7;
};

struct Combat {
    std::vector<Attaque> attaques;
};

// décision attendue du joueur actif (attaquants) ou du défenseur (bloqueurs)
enum class Declaration { Aucune, Attaquants, Bloqueurs };

enum class StatutJoueur { EnJeu, Perdu };

struct Joueur {
    std::string nom;
    StatutJoueur statut = StatutJoueur::EnJeu;
    bool aPiocheAVide = false;  // a pioché dans une bibliothèque vide depuis la dernière vérification
    int vie = 20;
    int terrainsJoues = 0;
    int energie = 0;
    std::vector<int> reserve = std::vector<int>(kNbMana, 0);  // indexée par Mana
    std::array<std::vector<ObjetId>, kNbZones> zones;

    std::vector<ObjetId>& zone(Zone z) { return zones[static_cast<int>(z)]; }
    const std::vector<ObjetId>& zone(Zone z) const { return zones[static_cast<int>(z)]; }
};

// Opérations de base, sans règle. Id invalide : std::out_of_range
struct Etat {
    std::vector<Joueur> joueurs;
    std::vector<Objet> objets;  // indexé par ObjetId, jamais supprimé
    JoueurId joueurActif = 0;
    int tour = 1;
    Etape etape = Etape::Principale1;
    Combat combat;
    Declaration declaration = Declaration::Aucune;
    std::vector<Declencheur> declencheursEnAttente;
    std::vector<EffetContinu> effets;
    int horodatage = 0;
    // sorts qui iront en exil au lieu du cimetière (remplacement)
    std::vector<ObjetId> exilerAuLieuDuCimetiere;
    ChoixEnAttente choix;
    std::vector<int> dernierChoix;  // réponse au dernier choix, lue par l'arbitre
    std::vector<ElementPile> pile;  // le sommet est le dernier
    JoueurId joueurAvecPriorite = 0;
    int passesConsecutives = 0;
    JoueurId joueurAttendu = 0;
    MiseEnPlace miseEnPlace;
    bool partieTerminee = false;
    JoueurId vainqueur = -1;  // -1 : partie en cours ou nulle
    bool modeBac = false;  // actions de bac à sable autorisées

    Phase phase() const { return phaseDe(etape); }
    int nbJoueurs() const { return static_cast<int>(joueurs.size()); }
    int nbObjets() const { return static_cast<int>(objets.size()); }
    bool joueurValide(JoueurId id) const { return id >= 0 && id < nbJoueurs(); }
    bool objetValide(ObjetId id) const { return id >= 0 && id < nbObjets(); }

    // 0 .. max-1 ; std::rand : la graine est donnée par srand à la création de la partie
    int tirer(int max);
    // Fisher-Yates
    void melanger(std::vector<ObjetId>& cartes);

    // le joueur reçoit la priorité et devient le joueur attendu
    void donnerPriorite(JoueurId joueur);
    void retirerEffets(ObjetId id);

    ObjetId creerObjet(std::shared_ptr<const Carte> carte, JoueurId proprietaire, Zone zone);

    // zone du propriétaire
    void deplacer(ObjetId id, Zone destination);
    // kAucunObjet si la bibliothèque est vide
    ObjetId piocher(JoueurId joueur);
    // sous la bibliothèque de son propriétaire
    void mettreAuFond(ObjetId id);
    void engager(ObjetId id, bool engage);
    void changerVie(JoueurId joueur, int delta);
    void finDuTour();
    int degagerTout(JoueurId joueur);
    void ajouterMana(JoueurId joueur, Mana mana, int quantite);
    // `depense` indexée par Mana
    void retirerMana(JoueurId joueur, const std::vector<int>& depense);
    // mana perdu
    int viderReserve(JoueurId joueur);
};

}
