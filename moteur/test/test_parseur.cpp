// Lecture du texte des cartes : capacités (Capacite), coûts (Cout) et cibles (Ciblage).
// Chaque cas vérifie soit que le terme générique est compris, soit qu'il est signalé comme non géré
// (supportee = false ou comprise = false), pour que rapport_cartes le liste.

#include <iostream>
#include <string>
#include <vector>

#include "magic/Capacite.hpp"
#include "magic/Ciblage.hpp"
#include "magic/Cout.hpp"

using namespace magic;

static int echecs = 0;

static void verifier(bool condition, const std::string& description) {
    if (condition) return;
    ++echecs;
    std::cerr << "ÉCHEC : " << description << '\n';
}

static Carte carte(const std::string& nom, const std::string& type, const std::string& texte) {
    Carte resultat;
    resultat.nom = nom;
    resultat.ligneType = type;
    resultat.texteOracle = texte;
    return resultat;
}

static std::vector<Capacite> capacites(const std::string& type, const std::string& texte, const std::string& nom = "Test") {
    return lireCapacites(carte(nom, type, texte));
}

static std::vector<Exigence> cibles(const std::string& type, const std::string& texte) {
    return lireExigences(carte("Test", type, texte), 0);
}

static bool contientGenre(const std::vector<GenreCible>& genres, GenreCible genre) {
    for (GenreCible g : genres) {
        if (g == genre) return true;
    }
    return false;
}

static void testerCouts() {
    const Cout simple = analyserCout("{2}{W}{W}");
    verifier(simple.reconnu && simple.total(0) == 4, "{2}{W}{W} coûte 4");

    const Cout complet = analyserCout("{X}{R/G}{T}{E}{E}{10}");
    verifier(complet.reconnu && complet.x == 1 && complet.hybrides.size() == 1 && complet.engager && complet.energie == 2 && complet.generique == 10,
             "{X}{R/G}{T}{E}{E}{10} est lu entièrement");

    for (const std::string symbole : {"{W/P}", "{2/W}", "{Q}", "{S}"}) {
        verifier(!analyserCout(symbole).reconnu, symbole + " n'est pas reconnu (sinon il serait gratuit)");
    }
    verifier(!analyserCout("{1}{R} // {2}{U}").reconnu, "un coût de carte scindée n'est pas un seul coût");
}

static void testerCapacitesDeMana() {
    const std::vector<Capacite> tresor = capacites("Artifact — Treasure", "{T}, Sacrifice this artifact: Add one mana of any color.");
    verifier(tresor.size() == 1 && tresor[0].genre == GenreCapacite::Mana && !tresor[0].supportee, "le Trésor (sacrifice) n'est pas supporté");

    const std::vector<Capacite> terrain = capacites("Land", "{T}: Add {C}{C}.\n{T}: Add {R} or {G}.\n({T}: Add {G}.)");
    verifier(terrain.size() == 3, "trois capacités de mana");
    verifier(!terrain[0].supportee, "Add {C}{C} n'est pas supporté (un seul mana produit)");
    verifier(terrain[1].supportee && terrain[1].mana().size() == 2, "Add {R} or {G} : deux choix");
    verifier(terrain[2].supportee && terrain[2].mana().size() == 1, "le rappel d'un terrain de base est sa capacité");

    const std::vector<Capacite> aura = capacites("Enchantment — Aura", "Enchant land\nEnchanted land has \"{T}: Add one mana of any color.\"");
    verifier(aura.empty(), "une capacité accordée entre guillemets n'est pas une capacité de l'Aura");
}

static void testerCapacitesActivees() {
    const std::vector<Capacite> simple = capacites("Creature", "{1}{R}, {T}: This creature deals 1 damage to any target.");
    verifier(simple.size() == 1 && simple[0].supportee && simple[0].cout.engager && simple[0].cout.total(0) == 2, "coût {1}{R}, {T} supporté");

    const std::vector<Capacite> phyrexian = capacites("Creature", "{W/P}: This creature gets +1/+1 until end of turn.");
    verifier(phyrexian.size() == 1 && !phyrexian[0].supportee, "coût phyrexian non supporté");

    const std::vector<Capacite> uneFois = capacites("Creature", "{1}: This creature gets +1/+0 until end of turn. Activate only once each turn.");
    verifier(uneFois.size() == 1 && !uneFois[0].supportee, "« Activate only once each turn » non supporté");

    const std::vector<Capacite> rituel = capacites("Creature", "{2}: Draw a card. Activate only as a sorcery.");
    verifier(rituel.size() == 1 && rituel[0].supportee && rituel[0].rituel, "« Activate only as a sorcery » supporté (rituel)");

    const std::vector<Capacite> equipement = capacites("Artifact — Equipment", "Equip legendary creature {1}\nEquip {3}");
    verifier(equipement.size() == 2 && !equipement[0].supportee, "Equip avec condition non supporté");
    verifier(equipement.size() == 2 && equipement[1].supportee && equipement[1].cout.total(0) == 3, "Equip {3} lu sur sa propre ligne");

    const std::vector<Capacite> planeswalker = capacites("Legendary Planeswalker — Saheeli", "+1: Create a token.\n−2: Draw a card.\n−X: Destroy stuff.", "Saheeli, the Gifted");
    verifier(planeswalker.size() == 3 && planeswalker[0].loyaute == 1 && planeswalker[1].loyaute == -2, "loyauté +1 et −2");
    verifier(planeswalker.size() == 3 && planeswalker[2].genre == GenreCapacite::Loyaute && !planeswalker[2].supportee, "loyauté −X non supportée");
}

static void testerEnergieEtTexteAffiche() {
    const std::vector<Capacite> tour = capacites("Artifact", "{T}, Pay five {E}: This artifact deals 3 damage to any target.");
    verifier(tour.size() == 1 && tour[0].supportee && tour[0].cout.energie == 5 && tour[0].cout.engager, "« Pay five {E} » coûte 5 énergies");

    const std::vector<Capacite> ere = capacites("Enchantment", "Pay six {E}, Sacrifice this enchantment: Draw three cards.");
    verifier(ere.size() == 1 && ere[0].cout.energie == 6 && !ere[0].supportee && ere[0].raison == "coût non géré : sacrifier",
             "« Pay six {E}, Sacrifice » : 6 énergies, le sacrifice n'est pas géré");

    Carte francaise = carte("Test", "Land", "When this land enters, you get {E}.\n{T}, Pay {E}: Add one mana of any color.");
    francaise.texteImprime = "Quand le Centre arrive, vous gagnez {E}.\n{T}, payez {E} : Ajoutez un mana de la couleur de votre choix.";
    const std::vector<Capacite> hub = lireCapacites(francaise);
    verifier(hub.size() == 2 && texteAffiche(francaise, hub[1]) == "{T}, payez {E} : Ajoutez un mana de la couleur de votre choix.", "texte affiché en français");

    Carte decalee = francaise;
    decalee.texteImprime = "Une seule ligne.";
    verifier(texteAffiche(decalee, hub[1]) == hub[1].texte, "lignes différentes : le texte Oracle");
}

static void testerDeclencheurs() {
    const std::vector<Capacite> soi = capacites("Creature",
        "When this creature enters, draw a card.\nWhen this creature dies, draw a card.\nWhenever this creature attacks, scry 1.");
    verifier(soi.size() == 3 && soi[0].declencheur == "entre" && soi[1].declencheur == "meurt" && soi[2].declencheur == "attaque", "entre, meurt, attaque");

    const std::vector<Capacite> nom = capacites("Legendary Creature", "When Gonti enters, draw a card.", "Gonti, Lord of Luxury");
    verifier(nom.size() == 1 && nom[0].declencheur == "entre", "déclencheur avec le nom raccourci de la carte");

    const std::vector<Capacite> landfall = capacites("Creature", "Landfall — Whenever a land you control enters, you get {E}.");
    verifier(landfall.size() == 1 && !landfall[0].supportee, "un mot de capacité ne cache plus le déclencheur");

    const std::vector<Capacite> etapes = capacites("Enchantment", "At the beginning of your upkeep, draw a card.\nWhenever you cast a spell, scry 1.");
    verifier(etapes.size() == 2 && etapes[0].declencheur == "entretien_du_controleur" && etapes[1].declencheur == "lance_sort", "entretien et lance_sort");

    const std::vector<Capacite> nonGeres = capacites("Creature",
        "Whenever you cast a noncreature spell, scry 1.\nWhenever this creature attacks or blocks, draw a card.\n"
        "When this creature enters, if you control an artifact, draw a card.");
    verifier(nonGeres.size() == 3, "trois déclencheurs lus");
    for (const Capacite& capacite : nonGeres) {
        verifier(!capacite.supportee && !capacite.raison.empty(), "non supporté avec une raison : " + capacite.texte);
    }
}

static void testerCibles() {
    const std::vector<Exigence> contresort = cibles("Instant", "Counter target creature spell.");
    verifier(contresort.size() == 1 && contientGenre(contresort[0].genres, GenreCible::Sort) && contientGenre(contresort[0].typesDuSort, GenreCible::Creature),
             "« creature spell » est un sort de créature");

    const std::vector<Exigence> enchantement = cibles("Instant", "Destroy target enchantment.");
    verifier(enchantement.size() == 1 && contientGenre(enchantement[0].genres, GenreCible::Enchantement), "target enchantment");

    const std::vector<Exigence> nonTerrain = cibles("Instant", "Destroy target nonland permanent.");
    verifier(nonTerrain.size() == 1 && contientGenre(nonTerrain[0].exclus, GenreCible::Terrain), "nonland permanent");

    const std::vector<Exigence> adverse = cibles("Instant", "Destroy target creature or planeswalker an opponent controls.");
    verifier(adverse.size() == 1 && adverse[0].genres.size() == 2 && adverse[0].controleur == 2, "contrôleur après deux types");

    const std::vector<Exigence> liste = cibles("Instant", "Destroy target artifact, enchantment, or land.");
    verifier(liste.size() == 1 && liste[0].genres.size() == 3 && liste[0].comprise, "artifact, enchantment, or land");

    const std::vector<Exigence> deux = cibles("Sorcery", "Destroy two target creatures.");
    verifier(deux.size() == 2 && !deux[0].differente && deux[1].differente, "deux cibles différentes");

    const std::vector<Exigence> autre = cibles("Instant", "Tap target creature. It deals 2 damage to any other target.");
    verifier(autre.size() == 2 && autre[1].genres.size() == 3 && autre[1].differente, "any other target");

    const std::vector<Exigence> joueur = lireExigencesDeLEffet("Look at the top card of target opponent's library.");
    verifier(joueur.size() == 1 && joueur[0].comprise && joueur[0].controleur == 2, "target opponent's library vise un adversaire");

    const std::vector<Exigence> renvoi = cibles("Instant", "Counter target spell. Its controller chooses new targets.");
    verifier(renvoi.size() == 1, "« new targets » n'est pas une nouvelle cible");

    const std::vector<Exigence> equiper = lireExigencesDeLEffet("Attach to target creature you control.");
    verifier(equiper.size() == 1 && equiper[0].controleur == 1, "Equip vise une créature du lanceur");

    const std::vector<Exigence> aura = cibles("Enchantment — Aura", "Enchant creature you control\nWhen this Aura enters, tap target creature.");
    verifier(aura.size() == 1 && aura[0].controleur == 1, "Enchant creature you control");

    for (const std::string texte : {"Return target creature card from your graveyard to your hand.", "Destroy up to one target artifact.",
                                    "Destroy target creature with flying.", "Destroy target attacking creature."}) {
        const std::vector<Exigence> exigences = cibles("Sorcery", texte);
        verifier(!exigences.empty() && !ciblesNonComprises(exigences).empty(), "cible signalée non comprise : " + texte);
    }
}

int main() {
    testerCouts();
    testerCapacitesDeMana();
    testerCapacitesActivees();
    testerEnergieEtTexteAffiche();
    testerDeclencheurs();
    testerCibles();
    if (echecs > 0) {
        std::cerr << echecs << " échec(s)\n";
        return 1;
    }
    std::cout << "test_parseur : tout est bon\n";
    return 0;
}
