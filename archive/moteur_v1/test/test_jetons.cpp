// Jetons : un jeton créé par le moteur (Servo du Module d'animation, de la Fabrication…)
// prend une des cartes importées de Scryfall (set tkld), tirée au hasard, donc une de ses images.

#include <cstdlib>
#include <iostream>
#include <memory>
#include <set>
#include <string>

#include "magic/Jetons.hpp"
#include "magic/Operation.hpp"

using namespace magic;

static int echecs = 0;

static void verifier(bool condition, const std::string& description) {
    if (condition) return;
    ++echecs;
    std::cerr << "ÉCHEC : " << description << '\n';
}

static Carte servo(const std::string& image) {
    Carte carte;
    carte.id = "servo-" + image;
    carte.nom = "Servo";
    carte.ligneType = "Token Artifact Creature — Servo";
    carte.force = "1";
    carte.endurance = "1";
    carte.image = image;
    return carte;
}

int main() {
    Etat etat;
    etat.joueurs.resize(2);
    Journal journal;
    Operation operation(etat, journal);

    // sans carte importée : jeton fabriqué par le moteur, sans image
    Jetons::vider();
    const ObjetId sansImage = operation.creerJeton(0, "Servo", kAucunObjet);
    verifier(etat.objets[sansImage].jeton, "le Servo est un jeton");
    verifier(etat.objets[sansImage].carte->image.empty(), "sans import, le Servo n'a pas d'image");
    verifier(etat.objets[sansImage].carte->estCreature(), "sans import, le Servo est une créature");

    // plusieurs illustrations : une au hasard, chacune peut sortir
    Jetons::enregistrer(std::vector<Carte>{servo("servo4.png"), servo("servo5.png"), servo("servo6.png")});
    std::set<std::string> vues;
    for (int i = 0; i < 60; ++i) {
        const ObjetId id = operation.creerJeton(1, "Servo", kAucunObjet);
        const Objet& objet = etat.objets[id];
        verifier(objet.jeton, "le Servo importé est un jeton");
        verifier(objet.carte->estCreature(), "le Servo importé est une créature");
        verifier(objet.carte->force == "1" && objet.carte->endurance == "1", "le Servo importé est 1/1");
        verifier(objet.controleur == 1 && objet.zone == Zone::ChampDeBataille, "le Servo arrive sur le champ de bataille de son créateur");
        vues.insert(objet.carte->image);
    }
    verifier(vues == std::set<std::string>{"servo4.png", "servo5.png", "servo6.png"}, "les trois illustrations du Servo sortent");

    // même graine, même illustration : une partie rejouée retrouve ses images
    std::srand(42);
    const std::string premiere = etat.objets[operation.creerJeton(0, "Servo", kAucunObjet)].carte->image;
    std::srand(42);
    verifier(etat.objets[operation.creerJeton(0, "Servo", kAucunObjet)].carte->image == premiere, "la graine fixe l'illustration");

    // un jeton non importé garde le repli
    const ObjetId thopter = operation.creerJeton(0, "Thopter", kAucunObjet);
    verifier(etat.objets[thopter].carte->aMotCle("Flying"), "le Thopter de repli a le vol");
    Jetons::vider();

    if (echecs > 0) {
        std::cerr << echecs << " échec(s)\n";
        return 1;
    }
    std::cout << "test_jetons : tout est bon\n";
    return 0;
}
