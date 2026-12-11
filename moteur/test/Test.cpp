#include "test/Test.hpp"

#include <cstdlib>
#include <iostream>

#include "ReglesREGLES.hh"
#include "cartes/LectureCapacites.hpp"
#include "codes/Types.hpp"
#include "store/Projection.hpp"

void verifier(bool condition, const std::string& message) {
    if (condition) {
        return;
    }
    std::cerr << "échec : " << message << "\n";
    std::exit(1);
}

std::shared_ptr<const Carte> fabriquerCreature(int force, int endurance, const std::vector<int>& motsCles) {
    Carte carte;
    carte.types = {type_creature};
    carte.motsCles = motsCles;
    carte.force = force;
    carte.endurance = endurance;
    return std::make_shared<const Carte>(carte);
}

std::shared_ptr<const Carte> fabriquerCarte(const std::vector<int>& types, const std::string& cout) {
    Carte carte;
    carte.types = types;
    carte.cout = lireCout(cout);
    return std::make_shared<const Carte>(carte);
}

std::shared_ptr<const Carte> fabriquerSort(int type, const std::string& cout, const std::string& texte, const std::string& nom) {
    Carte carte;
    carte.nom = nom;
    carte.nomAffiche = nom;
    carte.types = {type};
    carte.cout = lireCout(cout);
    lireTexte(carte, texte);
    verifier(carte.lignesNonLues.empty(), "texte du sort lu : " + texte);
    return std::make_shared<const Carte>(carte);
}

std::shared_ptr<const Carte> fabriquerTerrain() {
    Carte carte;
    carte.types = {type_de_base, type_terrain, type_plaine};
    carte.capacites = lireCapacites("", carte.types);
    carte.nomAffiche = "Plaine";
    return std::make_shared<const Carte>(carte);
}

Etat etatDeDepart() {
    Etat etat;
    etat.joueurs = {Joueur{"Alice"}, Joueur{"Bob"}};
    return etat;
}

int ajouterObjet(Etat& etat, std::shared_ptr<const Carte> carte, int joueur, int zone) {
    Objet objet;
    objet.id = etat.objets.size();
    objet.carte = carte;
    objet.proprietaire = joueur;
    objet.controleur = joueur;
    objet.zone = zone;
    objet.position = etat.dans(joueur, zone).size();
    etat.objets.push_back(objet);
    return objet.id;
}

Relecture projeterPuisRelire(const Etat& etat) {
    Journal journal;
    Hasard hasard(1);
    Relecture relecture(etat);
    chr::Shared_obj<REGLES> store = REGLES::create(journal, hasard, relecture);
    projeter(etat, *store);
    store->relire();
    return relecture;
}
