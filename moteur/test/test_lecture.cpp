#include "cartes/LectureCapacites.hpp"
#include "cartes/LectureCibles.hpp"
#include "cartes/LectureEffets.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Types.hpp"
#include "test/Test.hpp"

// texte oracle réel ; nom pour « X deals … »
static std::vector<Effet> lire(const std::string& texte, const std::string& nom, std::vector<ExigenceDeCible>& cibles) {
    std::vector<Effet> effets;
    verifier(lireEffets(normaliser(texte, nom), effets, cibles), "lu : " + texte);
    return effets;
}

static std::vector<Effet> lire(const std::string& texte) {
    std::vector<ExigenceDeCible> cibles;
    return lire(texte, "", cibles);
}

static void piocheVieEnergieRegard() {
    std::vector<Effet> glimmer = lire("Scry 2, then draw two cards. You get {E}{E} (two energy counters).");
    verifier(glimmer.size() == 3 && glimmer[0].genre == effet_regard && glimmer[0].quantite == 2, "Glimmer of Genius : regard 2");
    verifier(glimmer[1].genre == effet_piocher && glimmer[1].quantite == 2 && glimmer[2].genre == effet_gagner_energie && glimmer[2].quantite == 2,
             "Glimmer of Genius : pioche 2, énergie 2");
    std::vector<Effet> live = lire("You draw two cards, lose 2 life, and get {E}{E} (two energy counters).");
    verifier(live.size() == 3 && live[1].genre == effet_perdre_vie && live[1].quantite == 2 && live[2].quantite == 2, "Live Fast : liste après « you »");
    verifier(lire("Draw a card.")[0].quantite == 1, "« a card » : 1");
}

static void degatsAvecLeNomDeLaCarte() {
    std::vector<ExigenceDeCible> cibles;
    std::vector<Effet> effets = lire("Essence Extraction deals 3 damage to target creature and you gain 3 life.", "Essence Extraction", cibles);
    verifier(effets.size() == 2 && effets[0].genre == effet_infliger_degats && effets[0].quantite == 3 && effets[0].sujet == sujet_cible,
             "Essence Extraction : 3 dégâts à la cible");
    verifier(effets[1].genre == effet_gagner_vie && effets[1].sujet == sujet_controleur, "Essence Extraction : gain de vie");
    verifier(cibles.size() == 1 && cibles[0].types == std::vector<int>{type_creature} && !cibles[0].joueur, "cible : une créature");
    std::vector<ExigenceDeCible> toute;
    lire("Flame Lash deals 4 damage to any target.", "Flame Lash", toute);
    verifier(toute.size() == 1 && toute[0].joueur && toute[0].objet, "any target : joueur ou permanent");
}

static void exigencesDeCible() {
    ExigenceDeCible fragmentize;
    verifier(lireCible("target artifact or enchantment with mana value 4 or less", fragmentize), "Fragmentize lu");
    verifier(fragmentize.types == std::vector<int>({type_artefact, type_enchantement}) && fragmentize.valeurDeManaMaximum == 4, "Fragmentize : types et valeur");
    ExigenceDeCible shot;
    verifier(lireCible("target creature with power 3 or greater", shot) && shot.forceMinimum == 3, "force minimum");
    ExigenceDeCible timing;
    verifier(lireCible("target attacking or blocking creature", timing) && timing.attaquantOuBloqueur, "attaquante ou bloqueuse");
    ExigenceDeCible fairgrounds;
    verifier(lireCible("target creature an opponent controls", fairgrounds) && fairgrounds.controleur == controle_adversaire, "créature adverse");
    ExigenceDeCible kujar;
    verifier(lireCible("target creature you control", kujar) && kujar.controleur == controle_toi, "créature à soi");
    ExigenceDeCible mold;
    verifier(lireCible("target artifact, enchantment, or land", mold) && mold.types.size() == 3, "liste de trois types");
    ExigenceDeCible take;
    verifier(lireCible("target creature with flying", take) && take.motCle == mot_cle_vol, "avec le vol");
    ExigenceDeCible joueur;
    verifier(lireCible("target player", joueur) && joueur.joueur && !joueur.objet, "un joueur");
    ExigenceDeCible rien;
    verifier(!lireCible("target spell", rien), "sort ciblé : pas encore lu");
}

static void bonusEtMotsCles() {
    std::vector<Effet> larger = lire("Target creature gets +4/+4 and gains trample until end of turn.");
    verifier(larger.size() == 2 && larger[0].genre == effet_bonus && larger[0].force == 4 && larger[0].endurance == 4, "Larger Than Life : +4/+4");
    verifier(larger[1].genre == effet_donner_mot_cle && larger[1].valeur == mot_cle_pietinement && larger[1].cible == 0, "même cible : piétinement");
    std::vector<Effet> charge = lire("Creatures you control get +2/+1 until end of turn.");
    verifier(charge.size() == 1 && charge[0].sujet == sujet_tes_creatures && charge[0].endurance == 1, "Inspired Charge");
    std::vector<Effet> subtle = lire("Target creature gets -1/-1 until end of turn.");
    verifier(subtle[0].force == -1 && subtle[0].endurance == -1, "bonus négatif");
    std::vector<Effet> nature = lire("Target creature you control gains vigilance and trample until end of turn.");
    verifier(nature.size() == 2 && nature[0].valeur == mot_cle_vigilance && nature[1].valeur == mot_cle_pietinement, "deux mots-clés donnés");
}

static void autresActions() {
    verifier(lire("Destroy target creature with power 3 or greater. Scry 1.").size() == 2, "Skywhaler's Shot");
    verifier(lire("Return target tapped creature to its owner's hand. Scry 1.")[0].genre == effet_renvoyer_en_main, "Select for Inspection");
    std::vector<Effet> servos = lire("Create two 1/1 colorless Servo artifact creature tokens.");
    verifier(servos[0].genre == effet_creer_jeton && servos[0].quantite == 2 && servos[0].valeur == type_servo, "Servo Exhibition");
    verifier(lire("Target player discards two cards.")[0].genre == effet_defausser, "Mind Rot");
    std::vector<Effet> kujar = lire("Put a +1/+1 counter on target creature you control.");
    verifier(kujar[0].genre == effet_compteurs && kujar[0].quantite == 1 && kujar[0].sujet == sujet_cible, "compteur sur la cible");
    std::vector<Effet> turtle = lire("Put a +1/+1 counter on it.");
    verifier(turtle[0].sujet == sujet_source, "« it » sans cible : la source");
    verifier(lire("Tap target creature.")[0].genre == effet_engager, "engager");
}

static void phrasesNonLues() {
    std::vector<Effet> effets;
    std::vector<ExigenceDeCible> cibles;
    verifier(!lireEffets(normaliser("Destroy all creatures. You gain 1 life for each creature destroyed this way.", "Fumigate"), effets, cibles),
             "Fumigate : pas lu");
    verifier(effets.empty() && cibles.empty(), "rien ajouté si une phrase échoue");
}

static void lectureDUneCarte() {
    Carte carte;
    carte.nom = "Skywhaler's Shot";
    carte.types = {type_rituel};
    lireTexte(carte, "Destroy target creature with power 3 or greater. Scry 1. (Look at the top card of your library.)");
    verifier(carte.effets.size() == 2 && carte.cibles.size() == 1 && carte.lignesNonLues.empty(), "rituel entièrement lu");
    Carte roc;
    roc.nom = "Aetherstorm Roc";
    roc.types = {type_creature};
    lireTexte(roc, "Flying\nWhenever this creature or another creature you control enters, you get {E} (an energy counter).");
    verifier(roc.lignesNonLues.empty() && roc.effets.empty() && roc.capacites.size() == 1, "mots-clés et déclencheur lus");
}

static void modesEtFacultatif() {
    Carte carte;
    carte.nom = "Subtle Strike";
    carte.types = {type_ephemere};
    lireTexte(carte, "Choose one or both \xe2\x80\x94\n\xe2\x80\xa2 Target creature gets -1/-1 until end of turn.\n\xe2\x80\xa2 Put a +1/+1 counter on target creature.");
    verifier(carte.lignesNonLues.empty() && carte.effets.empty() && carte.modes.size() == 2, "deux modes");
    verifier(carte.modes[0].cibles.size() == 1 && carte.modes[1].effets[0].genre == effet_compteurs && carte.modes[1].effets[0].cible == 0, "cibles par mode");
    Carte inconnue;
    inconnue.types = {type_ephemere};
    lireTexte(inconnue, "Choose one \xe2\x80\x94\n\xe2\x80\xa2 Counter target spell.\n\xe2\x80\xa2 Draw a card.");
    verifier(inconnue.modes.size() == 2 && inconnue.modes[0].effets.empty() && inconnue.lignesNonLues.size() == 1, "mode illisible gardé vide");
    std::vector<Effet> effets = lire("You may draw a card.");
    verifier(effets.size() == 1 && effets[0].facultatif && effets[0].genre == effet_piocher, "you may");
}

// « then return that card » : même cible que l'exil, sujet suivi dans sa nouvelle zone
static void exilPuisRetour() {
    Carte carte;
    carte.nom = "Acrobatic Maneuver";
    carte.types = {type_ephemere};
    lireTexte(carte, "Exile target creature you control, then return that card to the battlefield under its owner's control.\nDraw a card.");
    verifier(carte.lignesNonLues.empty() && carte.cibles.size() == 1 && carte.effets.size() == 3, "lue en entier, une cible");
    verifier(carte.effets[0].genre == effet_exiler && carte.effets[1].genre == effet_mettre_en_jeu, "exil puis mise en jeu");
    verifier(carte.effets[1].sujet == sujet_cible && carte.effets[1].cible == carte.effets[0].cible, "même cible");
    std::vector<Effet> effets;
    std::vector<ExigenceDeCible> cibles;
    verifier(!lireEffets(normaliser("Return that card to the battlefield under its owner's control.", ""), effets, cibles),
             "« that card » sans cible avant : non lu");
}

int main() {
    piocheVieEnergieRegard();
    modesEtFacultatif();
    degatsAvecLeNomDeLaCarte();
    exigencesDeCible();
    bonusEtMotsCles();
    autresActions();
    phrasesNonLues();
    lectureDUneCarte();
    exilPuisRetour();
    return 0;
}
