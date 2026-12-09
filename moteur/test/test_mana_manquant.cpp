// manaManquant / xMaximum : ce que le frontend utilise pour désactiver « Lancer » et « Activer »
// quand la réserve de mana ne suffit pas.

#include <iostream>
#include <memory>
#include <string>

#include "magic/Partie.hpp"

using namespace magic;

static int echecs = 0;

static void verifier(bool condition, const std::string& description) {
    if (condition) return;
    ++echecs;
    std::cerr << "ÉCHEC : " << description << '\n';
}

static std::shared_ptr<const Carte> carte(const std::string& type, const std::string& cout, const std::string& texte) {
    auto resultat = std::make_shared<Carte>();
    resultat->nom = "Test";
    resultat->ligneType = type;
    resultat->coutMana = cout;
    resultat->texteOracle = texte;
    return resultat;
}

int main() {
    Etat etat;
    etat.joueurs.resize(2);
    const ObjetId sort = etat.creerObjet(carte("Instant", "{1}{R}", "Draw a card."), 0, Zone::Main);
    const ObjetId sortX = etat.creerObjet(carte("Sorcery", "{X}{G}", "Draw X cards."), 0, Zone::Main);
    const ObjetId module = etat.creerObjet(carte("Artifact", "{1}", "{2}, {T}: Draw a card."), 0, Zone::ChampDeBataille);

    verifier(manaManquant(etat, 0, sort) == 2, "réserve vide : il manque 2 mana pour {1}{R}");
    verifier(manaManquant(etat, 0, module, 0) == 2, "réserve vide : il manque 2 mana pour activer {2}");
    verifier(xMaximum(etat, 0, sortX) == -1, "réserve vide : {X}{G} n'est pas payable");

    // le joueur produit du mana, puis revient à la carte
    etat.ajouterMana(0, Mana::Vert, 1);
    verifier(manaManquant(etat, 0, sort) == 1, "{G} : il manque encore le {R}");
    verifier(manaManquant(etat, 0, module, 0) == 1, "{G} : il manque 1 mana pour {2}");
    verifier(xMaximum(etat, 0, sortX) == 0, "{G} : {X}{G} payable avec X = 0");

    etat.ajouterMana(0, Mana::Rouge, 1);
    etat.ajouterMana(0, Mana::Vert, 2);
    verifier(manaManquant(etat, 0, sort) == 0, "{G}{G}{G}{R} : {1}{R} payable");
    verifier(manaManquant(etat, 0, module, 0) == 0, "{G}{G}{G}{R} : {2} payable");
    verifier(xMaximum(etat, 0, sortX) == 3, "{G}{G}{G}{R} : X jusqu'à 3");
    verifier(manaManquant(etat, 0, sortX, -1, 5) == 2, "X = 5 : il manque 2 mana");

    if (echecs > 0) {
        std::cerr << echecs << " échec(s)\n";
        return 1;
    }
    std::cout << "test_mana_manquant : tout est bon\n";
    return 0;
}
