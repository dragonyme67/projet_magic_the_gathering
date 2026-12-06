#include "Test.hpp"

#include "magic/Couverture.hpp"
#include "magic/Script.hpp"

static magic::Carte creer(const std::string& type, const std::string& texte, const std::string& motCle = "") {
    magic::Carte carte;
    carte.nom = "Carte";
    carte.ligneType = type;
    carte.texteOracle = texte;
    if (!motCle.empty()) carte.motsCles.push_back(motCle);
    return carte;
}

class Script : public magic::ScriptCarte {
public:
    void resoudre(const magic::Etat&, const magic::ElementPile&, magic::Effets&) override {}
};

static void testClassement() {
    magic::Registre::vider();
    verifier(magic::evaluerCarte(creer("Creature — Test", "")).couverture == magic::Couverture::Implementee, "une créature sans texte est jouable");
    verifier(magic::evaluerCarte(creer("Basic Land — Plains", "({T}: Add {W}.)")).couverture == magic::Couverture::Implementee, "un terrain de base");
    verifier(magic::evaluerCarte(creer("Creature — Test", "Flying, vigilance\nCrew 2 (rappel)")).couverture == magic::Couverture::Implementee, "des mots-clés gérés");
    verifier(magic::evaluerCarte(creer("Creature — Test", "When this creature enters, you get {E}{E}.\n{T}: Add {G}.")).couverture == magic::Couverture::Implementee, "énergie à l'entrée et mana");
    verifier(magic::evaluerCarte(creer("Creature — Test", "Fabricate 2 (…)")).couverture == magic::Couverture::Implementee, "fabrication");
    verifier(magic::evaluerCarte(creer("Enchantment — Aura", "Enchant creature\nEnchanted creature gets +2/+2 and has flying.")).couverture == magic::Couverture::Implementee, "une aura lue dans le texte");
    verifier(magic::evaluerCarte(creer("Instant", "Draw two cards. You gain 2 life.")).couverture == magic::Couverture::Implementee, "un sort aux effets simples");

    const magic::RapportCarte partielle = magic::evaluerCarte(creer("Creature — Test", "Flying\nWhenever this creature attacks, destroy target land."));
    verifier(partielle.couverture == magic::Couverture::Partielle && partielle.manques.size() == 1, "un permanent dont un déclencheur n'a pas d'effet : partielle");
    verifier(magic::evaluerCarte(creer("Creature — Test", "Creatures you control get +1/+1.")).couverture == magic::Couverture::Partielle, "une capacité statique : partielle");
    verifier(magic::evaluerCarte(creer("Creature — Test", "Prowess")).couverture == magic::Couverture::Partielle, "un mot-clé non géré : partielle");

    const magic::RapportCarte non = magic::evaluerCarte(creer("Instant", "Destroy target creature."));
    verifier(non.couverture == magic::Couverture::NonImplementee && non.manques.size() == 1, "un sort sans effet connu : non implémentée");
}

static void testScript() {
    magic::Registre::vider();
    magic::Registre::enregistrer("Carte", std::make_shared<Script>());
    verifier(magic::evaluerCarte(creer("Instant", "Destroy target creature.")).couverture == magic::Couverture::Implementee, "avec un script écrit à la main, la carte est implémentée");
    verifier(magic::Registre::noms().size() == 1, "le registre le compte");
    magic::Registre::vider();
}

int main() {
    testClassement();
    testScript();
    return resumer();
}
