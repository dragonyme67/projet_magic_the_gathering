#include "test/Test.hpp"

#include <cstdlib>
#include <iostream>

#include "ReglesREGLES.hh"
#include "cartes/Chargement.hpp"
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

std::shared_ptr<const Carte> carteDuSet(const std::string& nom) {
    sqlite3* connexion = nullptr;
    sqlite3_stmt* requete = nullptr;
    sqlite3_open_v2("data/database.sqlite", &connexion, SQLITE_OPEN_READONLY, nullptr);
    sqlite3_prepare_v2(connexion, "SELECT id FROM Cartes WHERE code_set = 'kld' AND langue = 'en' AND nom = ?", -1, &requete, nullptr);
    sqlite3_bind_text(requete, 1, nom.c_str(), -1, SQLITE_TRANSIENT);
    std::string id = sqlite3_step(requete) == SQLITE_ROW ? colonne(requete, 0) : "";
    sqlite3_finalize(requete);
    sqlite3_close(connexion);
    std::vector<std::shared_ptr<const Carte>> cartes = lireCartes("data/database.sqlite", {LigneDeDeck{id, 1}});
    verifier(cartes.size() == 1, "carte du set : " + nom);
    verifier(cartes[0]->lignesNonLues.empty(), "carte lue en entier : " + nom);
    return cartes[0];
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
