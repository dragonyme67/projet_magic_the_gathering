// texte anglais → effets, cibles, capacités ; aucune partie jouée
#include "cartes/LectureCapacites.hpp"
#include "cartes/LectureCibles.hpp"
#include "cartes/LectureEffets.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Types.hpp"
#include "test/Test.hpp"

// nom de la carte pour « X deals … »
static std::vector<Effet> lire(const std::string& texte, const std::string& nom, std::vector<ExigenceDeCible>& cibles) {
    std::vector<Effet> effets;
    verifier(lireEffets(normaliser(texte, nom), effets, cibles), "lu : " + texte);
    return effets;
}

static std::vector<Effet> lire(const std::string& texte) {
    std::vector<ExigenceDeCible> cibles;
    return lire(texte, "", cibles);
}

// phrase refusée en entier : aucun effet, aucune cible gardés
static void verifierNonLu(const std::string& texte) {
    std::vector<Effet> effets;
    std::vector<ExigenceDeCible> cibles;
    verifier(!lireEffets(normaliser(texte, ""), effets, cibles), "pas lu : " + texte);
    verifier(effets.empty() && cibles.empty(), "rien gardé : " + texte);
}

static ExigenceDeCible cible(const std::string& texte) {
    ExigenceDeCible exigence;
    verifier(lireCible(texte, exigence), "cible lue : " + texte);
    return exigence;
}

static Carte lireCarte(const std::string& nom, int type, const std::string& texte) {
    Carte carte;
    carte.nom = nom;
    carte.types = {type};
    lireTexte(carte, texte);
    return carte;
}

// --- Cibles

static void ciblesParType() {
    verifier(cible("target artifact, enchantment, or land").types.size() == 3, "liste de trois types");
    ExigenceDeCible joueur = cible("target player");
    verifier(joueur.joueur && !joueur.objet, "un joueur");
    std::vector<ExigenceDeCible> cibles;
    lire("Flame Lash deals 4 damage to any target.", "Flame Lash", cibles);
    verifier(cibles.size() == 1 && cibles[0].joueur && cibles[0].objet, "any target : joueur ou permanent");
    verifier(cible("target noncreature spell").criteres.size() == 2, "sort ciblé : zone et type interdit");
}

static void ciblesParControleur() {
    verifier(cible("target creature you control").controleur == controle_toi, "créature à soi");
    verifier(cible("target creature an opponent controls").controleur == controle_adversaire, "créature adverse");
}

static void ciblesEnNombreVariable() {
    verifier(cible("up to one target creature").minimum == 0 && cible("up to one target creature").maximum == 1, "au plus une");
    verifier(cible("x target creatures").enNombreVariable(), "X cibles");
    verifier(cible("any number of target cards from your graveyard").maximum == nombre_libre, "autant que voulu, au cimetière");
}

static void ciblesParCondition() {
    ExigenceDeCible fragmentize = cible("target artifact or enchantment with mana value 4 or less");
    verifier(fragmentize.types == std::vector<int>({type_artefact, type_enchantement}) && fragmentize.valeurDeManaMaximum == 4, "types et valeur de mana");
    verifier(cible("target creature with power 3 or greater").forceMinimum == 3, "force minimum");
    verifier(cible("target creature with flying").motCle == mot_cle_vol, "avec le vol");
    verifier(cible("target attacking or blocking creature").attaquantOuBloqueur, "attaquante ou bloqueuse");
}

// --- Effets

static void piocheEtDefausse() {
    verifier(lire("Draw a card.")[0].quantite == 1, "« a card » : 1");
    verifier(lire("Target player discards two cards.")[0].genre == effet_defausser, "défausse");
}

static void degats() {
    std::vector<ExigenceDeCible> cibles;
    std::vector<Effet> effets = lire("Essence Extraction deals 3 damage to target creature and you gain 3 life.", "Essence Extraction", cibles);
    verifier(effets.size() == 2 && effets[0].genre == effet_infliger_degats && effets[0].quantite == 3 && effets[0].sujet == sujet_cible, "3 dégâts à la cible");
    verifier(effets[1].genre == effet_gagner_vie && effets[1].sujet == sujet_controleur, "gain de vie");
    verifier(cibles.size() == 1 && cibles[0].types == std::vector<int>{type_creature} && !cibles[0].joueur, "cible : une créature");
}

static void bonus() {
    std::vector<Effet> groupe = lire("Creatures you control get +2/+1 until end of turn.");
    verifier(groupe.size() == 1 && groupe[0].sujet == sujet_tes_creatures && groupe[0].endurance == 1, "toutes ses créatures");
    std::vector<Effet> malus = lire("Target creature gets -1/-1 until end of turn.");
    verifier(malus[0].force == -1 && malus[0].endurance == -1, "bonus négatif");
}

static void motsClesDonnes() {
    std::vector<Effet> deux = lire("Target creature you control gains vigilance and trample until end of turn.");
    verifier(deux.size() == 2 && deux[0].valeur == mot_cle_vigilance && deux[1].valeur == mot_cle_pietinement, "deux mots-clés");
    std::vector<Effet> avecBonus = lire("Target creature gets +4/+4 and gains trample until end of turn.");
    verifier(avecBonus.size() == 2 && avecBonus[0].genre == effet_bonus && avecBonus[0].force == 4 && avecBonus[0].endurance == 4, "+4/+4");
    verifier(avecBonus[1].genre == effet_donner_mot_cle && avecBonus[1].valeur == mot_cle_pietinement && avecBonus[1].cible == 0, "même cible : piétinement");
}

static void compteurs() {
    std::vector<Effet> surCible = lire("Put a +1/+1 counter on target creature you control.");
    verifier(surCible[0].genre == effet_compteurs && surCible[0].quantite == 1 && surCible[0].sujet == sujet_cible, "compteur sur la cible");
    verifier(lire("Put a +1/+1 counter on it.")[0].sujet == sujet_source, "« it » sans cible : la source");
}

static void jetons() {
    std::vector<Effet> servos = lire("Create two 1/1 colorless Servo artifact creature tokens.");
    verifier(servos[0].genre == effet_creer_jeton && servos[0].quantite == 2 && servos[0].valeur == type_servo, "deux Servos");
}

static void actionsSurUnPermanent() {
    verifier(lire("Tap target creature.")[0].genre == effet_engager, "engager");
    verifier(lire("Return target tapped creature to its owner's hand. Scry 1.")[0].genre == effet_renvoyer_en_main, "renvoyer en main");
    verifier(lire("Destroy target creature with power 3 or greater. Scry 1.").size() == 2, "détruire, puis regard");
}

// --- Enchaînements d'effets

static void plusieursEffets() {
    std::vector<Effet> phrases = lire("Scry 2, then draw two cards. You get {E}{E} (two energy counters).");
    verifier(phrases.size() == 3 && phrases[0].genre == effet_regard && phrases[0].quantite == 2, "regard 2");
    verifier(phrases[1].genre == effet_piocher && phrases[1].quantite == 2 && phrases[2].genre == effet_gagner_energie && phrases[2].quantite == 2,
             "pioche 2, énergie 2");
    std::vector<Effet> liste = lire("You draw two cards, lose 2 life, and get {E}{E} (two energy counters).");
    verifier(liste.size() == 3 && liste[1].genre == effet_perdre_vie && liste[1].quantite == 2 && liste[2].quantite == 2, "liste après « you »");
}

static void effetFacultatif() {
    std::vector<Effet> effets = lire("You may draw a card.");
    verifier(effets.size() == 1 && effets[0].facultatif && effets[0].genre == effet_piocher, "you may");
}

// « If you do » : appliqué seulement si effet facultatif accepté
static void paiementPuisSuite() {
    std::vector<Effet> effets = lire("You may pay {E}{E}. If you do, put a +1/+1 counter on it.");
    verifier(effets.size() == 2, "paiement et suite");
    verifier(effets[0].genre == effet_perdre_energie && effets[0].quantite == 2 && effets[0].facultatif && !effets[0].siFait, "pay {E}{E}");
    verifier(effets[1].genre == effet_compteurs && effets[1].siFait && !effets[1].facultatif, "if you do");
    verifierNonLu("If you do, draw a card.");
}

// « unless » : paiement proposé, sinon sacrifice
static void paiementOuSinon() {
    std::vector<Effet> effets = lire("Sacrifice this creature unless you pay {E}{E}.");
    verifier(effets.size() == 2 && effets[0].facultatif && effets[1].genre == effet_sacrifier && effets[1].sinon, "payer, sinon sacrifier");
}

static void quantiteCalculee() {
    std::vector<Effet> effets = lire("Destroy all creatures. You gain 1 life for each creature destroyed this way.");
    verifier(effets.size() == 2 && effets[1].quantite == 0 && effets[1].quantiteDe == quantite_nombre_retenu, "une vie par créature détruite");
}

// « that card » : même cible que l'exil, suivie dans sa nouvelle zone
static void exilPuisRetour() {
    Carte carte = lireCarte("Acrobatic Maneuver", type_ephemere,
                            "Exile target creature you control, then return that card to the battlefield under its owner's control.\nDraw a card.");
    verifier(carte.lignesNonLues.empty() && carte.cibles.size() == 1 && carte.effets.size() == 3, "lue en entier, une cible");
    verifier(carte.effets[0].genre == effet_exiler && carte.effets[1].genre == effet_mettre_en_jeu, "exil puis mise en jeu");
    verifier(carte.effets[1].sujet == sujet_cible && carte.effets[1].cible == carte.effets[0].cible, "même cible");
    verifierNonLu("Return that card to the battlefield under its owner's control.");
}

// première phrase lue, seconde non : tout refusé
static void phraseLueAMoitie() {
    verifierNonLu("Draw a card. You gain 1 life for each opponent.");
    verifierNonLu("Destroy all creatures. Take an extra turn after this one.");
}

// --- Cartes entières

static void sortEntier() {
    Carte carte = lireCarte("Skywhaler's Shot", type_rituel,
                            "Destroy target creature with power 3 or greater. Scry 1. (Look at the top card of your library.)");
    verifier(carte.effets.size() == 2 && carte.cibles.size() == 1 && carte.lignesNonLues.empty(), "rituel entièrement lu");
}

static void creatureEntiere() {
    Carte carte = lireCarte("Aetherstorm Roc", type_creature,
                            "Flying\nWhenever this creature or another creature you control enters, you get {E} (an energy counter).");
    verifier(carte.lignesNonLues.empty() && carte.effets.empty() && carte.capacites.size() == 1, "mots-clés et déclencheur lus");
}

// \xe2\x80\x94 : tiret long ; \xe2\x80\xa2 : puce
static void sortModal() {
    Carte carte = lireCarte("Subtle Strike", type_ephemere,
                            "Choose one or both \xe2\x80\x94\n\xe2\x80\xa2 Target creature gets -1/-1 until end of turn.\n\xe2\x80\xa2 Put a +1/+1 counter on target creature.");
    verifier(carte.lignesNonLues.empty() && carte.effets.empty() && carte.modes.size() == 2, "deux modes");
    verifier(carte.modes[0].cibles.size() == 1 && carte.modes[1].effets[0].genre == effet_compteurs && carte.modes[1].effets[0].cible == 0, "cibles par mode");
}

static void modeNonLu() {
    Carte carte = lireCarte("", type_ephemere, "Choose one \xe2\x80\x94\n\xe2\x80\xa2 Take an extra turn after this one.\n\xe2\x80\xa2 Draw a card.");
    verifier(carte.modes.size() == 2 && carte.modes[0].effets.empty() && carte.lignesNonLues.size() == 1, "mode illisible gardé vide");
}

int main() {
    ciblesParType();
    ciblesParControleur();
    ciblesParCondition();
    ciblesEnNombreVariable();

    piocheEtDefausse();
    degats();
    bonus();
    motsClesDonnes();
    compteurs();
    jetons();
    actionsSurUnPermanent();

    plusieursEffets();
    effetFacultatif();
    paiementPuisSuite();
    paiementOuSinon();
    quantiteCalculee();
    exilPuisRetour();
    phraseLueAMoitie();

    sortEntier();
    creatureEntiere();
    sortModal();
    modeNonLu();
    return 0;
}
