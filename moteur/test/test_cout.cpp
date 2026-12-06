#include "Test.hpp"

#include "magic/Cout.hpp"

static const int kBlanc = static_cast<int>(magic::Mana::Blanc);
static const int kRouge = static_cast<int>(magic::Mana::Rouge);
static const int kIncolore = static_cast<int>(magic::Mana::Incolore);

static std::vector<int> reserve(int blanc, int rouge, int incolore = 0) {
    std::vector<int> r(magic::kNbMana, 0);
    r[kBlanc] = blanc;
    r[kRouge] = rouge;
    r[kIncolore] = incolore;
    return r;
}

static void testAnalyse() {
    magic::Cout cout = magic::analyserCout("{2}{R}{R}");
    verifier(cout.generique == 2 && cout.couleurs[kRouge] == 2 && cout.total(0) == 4, "{2}{R}{R} vaut 4 mana dont 2 rouges");

    magic::Cout x = magic::analyserCout("{X}{X}{G}");
    verifier(x.x == 2 && x.total(3) == 7, "{X}{X}{G} avec X = 3 vaut 7");

    magic::Cout capacite = magic::analyserCout("{T}, Pay {E}{E}, {1}");
    verifier(capacite.engager && capacite.energie == 2 && capacite.generique == 1, "coût de capacité : engager, 2 énergie, {1}");

    magic::Cout hybride = magic::analyserCout("{W/U}{1}");
    verifier(hybride.hybrides.size() == 1 && hybride.total(0) == 2, "un symbole hybride compte pour 1");

    verifier(magic::analyserCout("").total(0) == 0, "coût vide");
}

static void testPaiement() {
    magic::Cout cout = magic::analyserCout("{2}{R}");
    std::vector<int> depense;
    int manque = -1;

    verifier(magic::payerCout(reserve(1, 2), cout, 0, depense, manque), "R R W paient {2}{R}");
    verifier(depense[kRouge] == 2 && depense[kBlanc] == 1 && manque == 0, "dépense : 2 rouges, 1 blanc");

    verifier(!magic::payerCout(reserve(0, 1), cout, 0, depense, manque) && manque == 2, "R seul : il manque 2");
    verifier(!magic::payerCout(reserve(5, 0), cout, 0, depense, manque) && manque == 1, "W W W W W : il manque le rouge");

    verifier(magic::payerCout(reserve(0, 1, 2), cout, 0, depense, manque) && depense[kIncolore] == 2, "le mana incolore paie le générique d'abord");

    magic::Cout hybride = magic::analyserCout("{W/R}{W/R}");
    verifier(magic::payerCout(reserve(1, 1), hybride, 0, depense, manque), "deux hybrides W/R payés par W et R");
    verifier(!magic::payerCout(reserve(1, 0), hybride, 0, depense, manque) && manque == 1, "un seul mana pour deux hybrides");
}

static void testDepenseChoisie() {
    magic::Cout cout = magic::analyserCout("{1}{R}");
    verifier(magic::depenseValide(reserve(1, 1), cout, 0, reserve(1, 1)), "W + R paient {1}{R}");
    verifier(!magic::depenseValide(reserve(2, 0), cout, 0, reserve(2, 0)), "sans rouge, le coût n'est pas couvert");
    verifier(!magic::depenseValide(reserve(1, 1), cout, 0, reserve(0, 3)), "plus que la réserve");
    verifier(!magic::depenseValide(reserve(1, 3), cout, 0, reserve(1, 2)), "trop de mana dépensé");
    verifier(!magic::depenseValide(reserve(1, 3), cout, 0, std::vector<int>(2, 0)), "mauvaise taille");
}

static void testMotsCles() {
    magic::Carte carte;
    carte.texteOracle = "Flying, vigilance\nCrew 2 (Tap any number of creatures)\nEquip {3}\nWhenever this creature attacks, draw a card.";
    verifier(carte.aMotCle("Flying") && carte.aMotCle("vigilance"), "deux mots-clés sur une ligne");
    verifier(!carte.aMotCle("Haste") && !carte.aMotCle("draw a card"), "pas de faux positif");
    verifier(carte.valeurMotCle("Crew") == 2 && carte.valeurMotCle("Equip") == 3 && carte.valeurMotCle("Fabricate") == -1, "valeur des mots-clés");

    magic::Carte base;
    base.motsCles.push_back("Haste");
    verifier(base.aMotCle("haste"), "mots-clés de la base");
}

int main() {
    testAnalyse();
    testPaiement();
    testDepenseChoisie();
    testMotsCles();
    return resumer();
}
