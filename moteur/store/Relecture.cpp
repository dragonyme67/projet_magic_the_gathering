#include "store/Relecture.hpp"

#include <stdexcept>

#include "ReglesREGLES.hh"
#include "store/Projection.hpp"

Relecture::Relecture(const Etat& avant) {
    for (const Joueur& joueur : avant.joueurs) {
        Joueur relu;
        relu.nom = joueur.nom;
        etat_.joueurs.push_back(relu);
    }
    for (const Objet& objet : avant.objets) {
        Objet relu;
        relu.id = objet.id;
        relu.carte = objet.carte;
        etat_.objets.push_back(relu);
    }
    caracteristiques_ = std::vector<Caracteristiques>(avant.objets.size());
    etat_.jetons = avant.jetons;
}

void Relecture::relier(REGLES& store) {
    store_ = &store;
}

void Relecture::copier(int copie, int original) {
    if (store_ == nullptr) {
        throw std::runtime_error("relecture sans store : copie impossible");
    }
    std::shared_ptr<const Carte> carte = objetRelu(original).carte;
    objetRelu(copie).carte = carte;
    projeterCarte(objetRelu(copie), *store_);
}

Objet& Relecture::objetRelu(int id) {
    while (etat_.objets.size() <= id) {
        Objet cree;
        cree.id = etat_.objets.size();
        etat_.objets.push_back(cree);
        caracteristiques_.push_back(Caracteristiques());
    }
    return etat_.objets[id];
}

Caracteristiques& Relecture::caracteristiquesRelues(int id) {
    objetRelu(id);
    return caracteristiques_[id];
}

void Relecture::declencheurEnAttente(int source, int capacite, int controleur, int cause) {
    etat_.declencheurs.push_back(DeclencheurEnAttente{source, capacite, controleur, cause});
}

void Relecture::jeton(int id, int carte) {
    objetRelu(id).jeton = carte;
    if (carte != jeton_copie) {
        objetRelu(id).carte = etat_.jetons.at(carte);
    }
}

void Relecture::tour(int numero) {
    etat_.tour = numero;
}

void Relecture::joueurActif(int joueur) {
    etat_.joueurActif = joueur;
}

void Relecture::etape(int code) {
    etat_.etape = code;
}

void Relecture::attente(int joueur, int decision) {
    etat_.joueurAttendu = joueur;
    etat_.decisionAttendue = decision;
}

void Relecture::passes(int nombre) {
    etat_.passesDePriorite = nombre;
}

void Relecture::partieTerminee() {
    etat_.partieTerminee = true;
}

void Relecture::vainqueur(int joueur) {
    etat_.vainqueur = joueur;
}

void Relecture::aPerdu(int joueur) {
    etat_.joueurs.at(joueur).aPerdu = true;
}

void Relecture::terrainsJoues(int joueur, int nombre) {
    etat_.joueurs.at(joueur).terrainsJoues = nombre;
}

void Relecture::sortsLances(int joueur, int nombre) {
    etat_.joueurs.at(joueur).sortsLances = nombre;
}

void Relecture::marqueurPose(int joueur) {
    etat_.joueurs.at(joueur).marqueurPose = true;
}

void Relecture::mana(int joueur, int couleur, int nombre) {
    etat_.joueurs.at(joueur).mana.at(couleur) = nombre;
}

void Relecture::aPiocheDansLeVide(int joueur) {
    etat_.joueurs.at(joueur).aPiocheDansUneBibliothequeVide = true;
}

void Relecture::vie(int joueur, int points) {
    etat_.joueurs.at(joueur).vie = points;
}

void Relecture::objet(int id, int controleur, int zone) {
    objetRelu(id).controleur = controleur;
    objetRelu(id).zone = zone;
}

void Relecture::proprietaire(int id, int joueur) {
    objetRelu(id).proprietaire = joueur;
}

void Relecture::position(int id, int rang) {
    objetRelu(id).position = rang;
}

void Relecture::engage(int id) {
    objetRelu(id).engage = true;
}

void Relecture::loyaute(int id, int loyaute) {
    objetRelu(id).loyaute = loyaute;
}

void Relecture::loyauteActiveeAuTour(int id, int tour) {
    objetRelu(id).loyauteActiveeAuTour = tour;
}

void Relecture::attaquePlaneswalker(int attaquant, int planeswalker) {
    attaqueDe(attaquant).planeswalker = planeswalker;
}

void Relecture::attacheA(int id, int cible) {
    objetRelu(id).attacheA = cible;
}

void Relecture::arriveAuTour(int id, int tour) {
    objetRelu(id).arriveAuTour = tour;
}

void Relecture::degatsMarques(int id, int nombre) {
    objetRelu(id).degatsMarques = nombre;
}

void Relecture::blesseParContactMortel(int id) {
    objetRelu(id).blesseParContactMortel = true;
}

void Relecture::compteur(int id, int force, int endurance, int nombre) {
    objetRelu(id).compteurs.push_back(Compteur{force, endurance, nombre});
}

void Relecture::elementPile(int id, int position, int genre, int source, int controleur, int capacite, int x, int mode) {
    elementsParPosition_[position] = ElementPile{id, genre, source, controleur, capacite, x, mode};
}

void Relecture::cibleElement(int element, int rang, int estUnJoueur, int id) {
    cibles_[element][rang] = Cible{estUnJoueur != 0, id};
}

void Relecture::retenu(int element, int objet, int role) {
    retenus_[element].push_back(Retenu{objet, role});
}

void Relecture::nombreRetenu(int element, int nombre) {
    nombresRetenus_[element] = nombre;
}

void Relecture::finir() {
    for (const std::pair<const int, ElementPile>& place : elementsParPosition_) {
        ElementPile element = place.second;
        for (const std::pair<const int, Cible>& cible : cibles_[element.id]) {
            element.cibles.resize(cible.first + 1, Cible{false, -1});   // -1 : rang sans cible
            element.cibles[cible.first] = cible.second;
        }
        element.retenus = retenus_[element.id];
        element.nombreRetenu = nombresRetenus_[element.id];
        etat_.pile.push_back(element);
    }
}

// attaque et bloque relus dans n'importe quel ordre
Attaque& Relecture::attaqueDe(int attaquant) {
    for (Attaque& attaque : etat_.combat) {
        if (attaque.attaquant == attaquant) {
            return attaque;
        }
    }
    etat_.combat.push_back(Attaque{attaquant});
    return etat_.combat.back();
}

void Relecture::attaque(int attaquant, int joueur) {
    attaqueDe(attaquant).joueur = joueur;
}

void Relecture::bloque(int bloqueur, int attaquant) {
    attaqueDe(attaquant).bloqueurs.push_back(bloqueur);
}

void Relecture::repartition(int attaquant, int bloqueur, int degats) {
    attaqueDe(attaquant).repartition[bloqueur] = degats;
}

void Relecture::energie(int joueur, int nombre) {
    etat_.joueurs[joueur].energie = nombre;
}

void Relecture::bonus(int objet, int force, int endurance, int duree, int source) {
    etat_.effets.push_back(EffetContinu{effet_bonus, objet, force, endurance, -1, duree, source});
}

void Relecture::effetType(int objet, int type, int duree, int source) {
    etat_.effets.push_back(EffetContinu{effet_devenir_creature, objet, 0, 0, -1, duree, source, type});
}

void Relecture::preventionSource(int joueur, int source, int duree) {
    etat_.effets.push_back(EffetContinu{effet_prevenir_source, -1, 0, 0, -1, duree, source, type_creature, joueur});
}

void Relecture::controleARendre(int objet, int joueur, int duree) {
    etat_.effets.push_back(EffetContinu{effet_prendre_controle, objet, 0, 0, -1, duree, 0, type_creature, joueur});
}

void Relecture::exilALaFin(int objet) {
    etat_.effets.push_back(EffetContinu{effet_exiler, objet});
}

void Relecture::exileePar(int id, int source, int lien) {
    objetRelu(id).exileePar = source;
    objetRelu(id).lienDExil = lien;
}

void Relecture::jouable(int id, int joueur, int duree, int avecToutMana) {
    objetRelu(id).jouablePar = joueur;
    objetRelu(id).dureeJouable = duree;
    objetRelu(id).payeeAvecToutMana = avecToutMana != 0;
}

void Relecture::exileeApresResolution(int id) {
    objetRelu(id).exileeApresResolution = true;
}

void Relecture::typeDeduit(int objet, int type) {
    caracteristiquesRelues(objet).types.push_back(type);
}

void Relecture::preventionCombat(int duree, int source) {
    etat_.effets.push_back(EffetContinu{effet_prevenir_combat, -1, 0, 0, -1, duree, source});
}

void Relecture::effetMotCle(int objet, int motCle, int duree, int source) {
    etat_.effets.push_back(EffetContinu{effet_donner_mot_cle, objet, 0, 0, motCle, duree, source});
}

void Relecture::choixEnAttente(int joueur, int genre, int source, int capacite, int min, int max) {
    etat_.choix.joueur = joueur;
    etat_.choix.genre = genre;
    etat_.choix.source = source;
    etat_.choix.capacite = capacite;
    etat_.choix.min = min;
    etat_.choix.max = max;
}

void Relecture::option(int rang, int valeur) {
    if (etat_.choix.options.size() <= rang) {
        etat_.choix.options.resize(rang + 1, -1);
    }
    etat_.choix.options[rang] = valeur;
}

void Relecture::choixReprise(int element, int rangDEffet) {
    etat_.choix.element = element;
    etat_.choix.rangDEffet = rangDEffet;
}

// 00_store ne garde qu'un refus
void Relecture::refus(int code, int valeur) {
    if (aRefuse_) {
        throw std::runtime_error("plusieurs refus relus");
    }
    aRefuse_ = true;
    codeDuRefus_ = code;
    valeurDuRefus_ = valeur;
}

void Relecture::stats(int id, int force, int endurance) {
    caracteristiquesRelues(id).force = force;
    caracteristiquesRelues(id).endurance = endurance;
}

void Relecture::aMotCle(int id, int motCle) {
    caracteristiquesRelues(id).motsCles.push_back(motCle);
}

void Relecture::malDInvocation(int id) {
    caracteristiquesRelues(id).malDInvocation = true;
}

const Etat& Relecture::etat() const {
    return etat_;
}

const std::vector<Caracteristiques>& Relecture::caracteristiques() const {
    return caracteristiques_;
}

bool Relecture::aRefuse() const {
    return aRefuse_;
}

int Relecture::codeDuRefus() const {
    return codeDuRefus_;
}

int Relecture::valeurDuRefus() const {
    return valeurDuRefus_;
}
