#include "Test.hpp"

#include "magic/Explicateur.hpp"

static magic::Carte creature(const std::string& nom, const std::string& force, const std::string& endurance, const std::string& motCle = "") {
    magic::Carte carte;
    carte.nom = nom;
    carte.ligneType = "Creature — Test";
    carte.force = force;
    carte.endurance = endurance;
    if (!motCle.empty()) carte.motsCles.push_back(motCle);
    return carte;
}

static std::vector<magic::Deck> decksDeCombat() {
    std::vector<magic::Carte> cartes;
    cartes.push_back(creature("Ours", "2", "2"));
    cartes.push_back(creature("Loup", "2", "2"));
    cartes.push_back(creature("Geant", "4", "4"));
    cartes.push_back(creature("Rat", "1", "1"));
    cartes.push_back(creature("Faucon", "1", "1", "Flying"));
    cartes.push_back(creature("Araignee", "1", "3", "Reach"));
    cartes.push_back(creature("Duelliste", "2", "2", "First strike"));
    cartes.push_back(creature("Frappeur", "2", "2", "Double strike"));
    cartes.push_back(creature("Colosse", "3", "3", "Trample"));
    cartes.push_back(creature("Vampire", "2", "2", "Lifelink"));
    cartes.push_back(creature("Rodeur", "2", "2", "Menace"));
    cartes.push_back(creature("Veilleur", "2", "2", "Vigilance"));
    cartes.push_back(creature("Mur", "0", "4", "Defender"));
    cartes.push_back(creature("Serpent", "2", "2", "Deathtouch"));

    std::vector<magic::Deck> decks(2);
    decks[0].joueur = "Alice";
    decks[1].joueur = "Bob";
    decks[0].cartes = cartes;
    decks[1].cartes = cartes;
    return decks;
}

static magic::ObjetId trouver(const magic::Partie& partie, magic::JoueurId joueur, const std::string& nom) {
    for (const magic::Objet& objet : partie.etat().objets) {
        if (objet.proprietaire == joueur && objet.carte->nom == nom) return objet.id;
    }
    return magic::kAucunObjet;
}

static magic::ObjetId mettre(magic::Partie& partie, magic::JoueurId joueur, const std::string& nom) {
    const magic::ObjetId id = trouver(partie, joueur, nom);
    partie.modeBac(true);
    partie.appliquer(joueur, magic::Action::deplacer(id, magic::Zone::ChampDeBataille));
    partie.modeBac(false);
    return id;
}

// Alice et Bob ont déjà leurs créatures ; on arrive à la déclaration des attaquants du tour 3 d'Alice
static magic::Partie partieDeCombat(const std::vector<std::string>& alice, const std::vector<std::string>& bob) {
    magic::Partie partie(decksDeCombat(), 1);
    for (const std::string& nom : alice) mettre(partie, 0, nom);
    for (const std::string& nom : bob) mettre(partie, 1, nom);
    partie.modeBac(true);
    partie.appliquer(0, magic::Action::finDuTour());
    partie.appliquer(1, magic::Action::finDuTour());
    partie.modeBac(false);
    allerEn(partie, magic::Etape::Attaquants);
    return partie;
}

static magic::Lien lien(magic::ObjetId de, magic::Cible vers) {
    magic::Lien l;
    l.de = de;
    l.vers = vers;
    return l;
}

static magic::Resultat attaquer(magic::Partie& partie, const std::vector<magic::ObjetId>& attaquants) {
    std::vector<magic::Lien> liens;
    for (magic::ObjetId id : attaquants) liens.push_back(lien(id, magic::Cible::deJoueur(1)));
    return partie.appliquer(0, magic::Action::declarerAttaquants(liens));
}

// total des dégâts que l'objet a reçus d'après le journal (les créatures mortes perdent leurs marques)
static int degatsRecus(const magic::Partie& partie, magic::ObjetId cible) {
    int total = 0;
    for (const magic::Evenement& e : partie.journal()) {
        if (e.regle == "degats_objet" && e.parametres.at("cible") == cible) total += e.parametres.at("montant");
    }
    return total;
}

static void passerLesDeux(magic::Partie& partie) {
    partie.appliquer(partie.etat().joueurAttendu, magic::Action::passerPriorite());
    partie.appliquer(partie.etat().joueurAttendu, magic::Action::passerPriorite());
}

static void testAttaqueNonBloquee() {
    magic::Partie partie = partieDeCombat({"Ours"}, {});
    const magic::ObjetId ours = trouver(partie, 0, "Ours");
    verifier(partie.etat().declaration == magic::Declaration::Attaquants && partie.etat().joueurAttendu == 0, "Alice doit déclarer ses attaquants");
    verifier(partie.appliquer(0, magic::Action::passerPriorite()).regle == "declaration_en_attente", "pas de passage de priorité avant la déclaration");

    magic::Resultat declaration = attaquer(partie, {ours});
    verifier(declaration.accepte && declaration.evenements[0].regle == "declarer_attaquants", "déclaration acceptée");
    verifier(declaration.evenements[1].regle == "attaquant_vers_joueur" && declaration.evenements[1].texte == "Ours attaque Bob.", "phrase : " + declaration.evenements[1].texte);
    verifier(declaration.evenements[2].regle == "engager" && declaration.evenements[2].cause == declaration.evenements[1].id, "l'attaquant s'engage à cause de sa déclaration");
    verifier(declaration.evenements[2].source == "arbitre", "c'est l'arbitre qui l'engage");
    verifier(partie.etat().objets[ours].engage, "l'ours est engagé");
    verifier(partie.etat().declaration == magic::Declaration::Aucune && partie.etat().joueurAttendu == 0, "Alice reçoit la priorité");

    passerLesDeux(partie);
    verifier(partie.etat().etape == magic::Etape::Bloqueurs && partie.etat().declaration == magic::Declaration::Aucune, "Bob n'a aucune créature : pas de déclaration de bloqueurs");
    passerLesDeux(partie);
    verifier(partie.etat().etape == magic::Etape::Degats, "étape des dégâts");
    verifier(partie.etat().joueurs[1].vie == 18, "Bob perd 2 PV");

    const std::vector<magic::Evenement>& journal = partie.journal();
    int degats = -1;
    for (const magic::Evenement& e : journal) {
        if (e.regle == "degats_joueur") degats = e.id;
    }
    verifier(degats >= 0 && journal[journal[degats].cause].regle == "debut_etape", "les dégâts ont pour cause le début de l'étape");
    verifier(journal[degats].texte == "Ours inflige 2 dégât(s) à Bob (18 PV).", "phrase : " + journal[degats].texte);

    passerLesDeux(partie);
    passerLesDeux(partie);
    verifier(partie.etat().etape == magic::Etape::Principale2 && partie.etat().combat.attaques.empty(), "le combat est retiré après la fin du combat");
}

static void testBlocage() {
    magic::Partie partie = partieDeCombat({"Ours"}, {"Loup"});
    const magic::ObjetId ours = trouver(partie, 0, "Ours");
    const magic::ObjetId loup = trouver(partie, 1, "Loup");
    attaquer(partie, {ours});
    passerLesDeux(partie);
    verifier(partie.etat().etape == magic::Etape::Bloqueurs && partie.etat().declaration == magic::Declaration::Bloqueurs, "Bob doit déclarer ses bloqueurs");
    verifier(partie.etat().joueurAttendu == 1 && partie.etat().joueurAvecPriorite == 0, "c'est à Bob d'agir, Alice garde la priorité");
    verifier(partie.appliquer(0, magic::Action::passerPriorite()).regle == "declaration_en_attente", "Alice ne peut pas passer");
    verifier(attaquer(partie, {ours}).regle == "pas_de_declaration", "Alice n'a pas de déclaration à faire");

    magic::Resultat blocage = partie.appliquer(1, magic::Action::declarerBloqueurs({lien(loup, magic::Cible::deObjet(ours))}));
    verifier(blocage.accepte && blocage.evenements[1].regle == "bloquer" && blocage.evenements[1].texte == "Loup bloque Ours.", "le loup bloque l'ours");
    verifier(partie.etat().combat.attaques[0].bloqueurs.size() == 1 && partie.etat().joueurAttendu == 0, "Alice reçoit la priorité");

    passerLesDeux(partie);
    verifier(partie.etat().etape == magic::Etape::Degats, "pas d'initiative : étape des dégâts");
    verifier(degatsRecus(partie, ours) == 2 && degatsRecus(partie, loup) == 2, "chacun reçoit 2 dégâts");
    verifier(partie.etat().joueurs[1].vie == 20, "Bob ne perd pas de vie");
    verifier(partie.etat().objets[ours].zone == magic::Zone::Cimetiere && partie.etat().objets[loup].zone == magic::Zone::Cimetiere, "les deux créatures meurent");
}

static void testBloqueursAucun() {
    magic::Partie partie = partieDeCombat({"Ours"}, {"Loup"});
    attaquer(partie, {trouver(partie, 0, "Ours")});
    passerLesDeux(partie);
    magic::Resultat rien = partie.appliquer(1, magic::Action::declarerBloqueurs({}));
    verifier(rien.accepte && rien.evenements[0].regle == "aucun_blocage", "Bob ne bloque pas");
    passerLesDeux(partie);
    verifier(partie.etat().joueurs[1].vie == 18, "l'ours n'est pas bloqué");
}

static void testVolEtPortee() {
    magic::Partie partie = partieDeCombat({"Faucon"}, {"Ours", "Araignee"});
    const magic::ObjetId faucon = trouver(partie, 0, "Faucon");
    const magic::ObjetId ours = trouver(partie, 1, "Ours");
    const magic::ObjetId araignee = trouver(partie, 1, "Araignee");
    attaquer(partie, {faucon});
    passerLesDeux(partie);

    magic::Resultat sol = partie.appliquer(1, magic::Action::declarerBloqueurs({lien(ours, magic::Cible::deObjet(faucon))}));
    verifier(sol.regle == "bloqueur_vol" && sol.parametres.at("objet") == ours, "une créature au sol ne bloque pas le vol");
    verifier(partie.appliquer(1, magic::Action::declarerBloqueurs({lien(araignee, magic::Cible::deObjet(faucon))})).accepte, "la portée bloque le vol");
}

static void testInitiative() {
    magic::Partie partie = partieDeCombat({"Duelliste"}, {"Ours"});
    const magic::ObjetId duelliste = trouver(partie, 0, "Duelliste");
    const magic::ObjetId ours = trouver(partie, 1, "Ours");
    attaquer(partie, {duelliste});
    passerLesDeux(partie);
    partie.appliquer(1, magic::Action::declarerBloqueurs({lien(ours, magic::Cible::deObjet(duelliste))}));
    passerLesDeux(partie);
    verifier(partie.etat().etape == magic::Etape::DegatsInitiative, "une créature avec l'initiative : étape de dégâts supplémentaire");
    verifier(degatsRecus(partie, ours) == 2 && degatsRecus(partie, duelliste) == 0, "seul le duelliste frappe d'abord");
    passerLesDeux(partie);
    verifier(partie.etat().etape == magic::Etape::Degats, "puis les dégâts normaux");
}

static void testDoubleInitiative() {
    magic::Partie partie = partieDeCombat({"Frappeur"}, {});
    attaquer(partie, {trouver(partie, 0, "Frappeur")});
    passerLesDeux(partie);
    passerLesDeux(partie);
    verifier(partie.etat().etape == magic::Etape::DegatsInitiative && partie.etat().joueurs[1].vie == 18, "première frappe : 2 dégâts");
    passerLesDeux(partie);
    verifier(partie.etat().etape == magic::Etape::Degats && partie.etat().joueurs[1].vie == 16, "seconde frappe : 2 dégâts de plus");
}

static void testPietinement() {
    magic::Partie partie = partieDeCombat({"Colosse"}, {"Rat"});
    const magic::ObjetId colosse = trouver(partie, 0, "Colosse");
    const magic::ObjetId rat = trouver(partie, 1, "Rat");
    attaquer(partie, {colosse});
    passerLesDeux(partie);
    partie.appliquer(1, magic::Action::declarerBloqueurs({lien(rat, magic::Cible::deObjet(colosse))}));

    verifier(partie.appliquer(0, magic::Action::repartirDegats(colosse, {0, 3})).regle == "repartition_letal", "le rat doit recevoir un dégât létal avant le surplus");
    verifier(partie.appliquer(0, magic::Action::repartirDegats(colosse, {1})).regle == "repartition_nombre", "un nombre par bloqueur, plus le surplus");
    verifier(partie.appliquer(0, magic::Action::repartirDegats(colosse, {1, 1})).regle == "repartition_somme", "il faut répartir toute la force");
    verifier(partie.appliquer(1, magic::Action::repartirDegats(colosse, {1, 2})).regle == "pas_la_priorite", "Bob n'a pas la priorité");

    passerLesDeux(partie);
    verifier(degatsRecus(partie, rat) == 1 && partie.etat().joueurs[1].vie == 18, "répartition automatique : 1 au rat, 2 au joueur");
}

static void testRepartitionChoisie() {
    magic::Partie partie = partieDeCombat({"Geant"}, {"Ours", "Loup"});
    const magic::ObjetId geant = trouver(partie, 0, "Geant");
    const magic::ObjetId ours = trouver(partie, 1, "Ours");
    const magic::ObjetId loup = trouver(partie, 1, "Loup");
    attaquer(partie, {geant});
    passerLesDeux(partie);
    partie.appliquer(1, magic::Action::declarerBloqueurs({lien(ours, magic::Cible::deObjet(geant)), lien(loup, magic::Cible::deObjet(geant))}));

    verifier(partie.appliquer(0, magic::Action::repartirDegats(geant, {1, 2, 1})).regle == "repartition_pietinement", "sans piétinement, rien ne passe au joueur");
    verifier(partie.appliquer(0, magic::Action::repartirDegats(geant, {1, 3, 0})).accepte, "répartition 1 + 3");
    verifier(partie.journal().back().regle == "repartir_degats", "événement repartir_degats");
    passerLesDeux(partie);
    verifier(degatsRecus(partie, ours) == 1 && degatsRecus(partie, loup) == 3, "l'ours reçoit 1, le loup 3");
    verifier(degatsRecus(partie, geant) == 4, "le géant reçoit 2 + 2");
}

static void testRepartitionAutomatique() {
    magic::Partie partie = partieDeCombat({"Geant"}, {"Ours", "Loup"});
    const magic::ObjetId geant = trouver(partie, 0, "Geant");
    const magic::ObjetId ours = trouver(partie, 1, "Ours");
    const magic::ObjetId loup = trouver(partie, 1, "Loup");
    attaquer(partie, {geant});
    passerLesDeux(partie);
    partie.appliquer(1, magic::Action::declarerBloqueurs({lien(ours, magic::Cible::deObjet(geant)), lien(loup, magic::Cible::deObjet(geant))}));
    passerLesDeux(partie);
    verifier(degatsRecus(partie, ours) == 2 && degatsRecus(partie, loup) == 2, "automatique : létal au premier, le reste au dernier");
}

static void testContactMortelEtLienDeVie() {
    magic::Partie partie = partieDeCombat({"Serpent"}, {"Geant", "Ours"});
    const magic::ObjetId serpent = trouver(partie, 0, "Serpent");
    const magic::ObjetId geant = trouver(partie, 1, "Geant");
    const magic::ObjetId ours = trouver(partie, 1, "Ours");
    attaquer(partie, {serpent});
    passerLesDeux(partie);
    partie.appliquer(1, magic::Action::declarerBloqueurs({lien(geant, magic::Cible::deObjet(serpent)), lien(ours, magic::Cible::deObjet(serpent))}));
    passerLesDeux(partie);
    verifier(degatsRecus(partie, geant) == 1 && degatsRecus(partie, ours) == 1, "le contact mortel rend 1 dégât létal : 1 à chaque bloqueur");
}

static void testLienDeVie() {
    magic::Partie partie = partieDeCombat({"Vampire"}, {});
    attaquer(partie, {trouver(partie, 0, "Vampire")});
    passerLesDeux(partie);
    passerLesDeux(partie);
    verifier(partie.etat().joueurs[0].vie == 22 && partie.etat().joueurs[1].vie == 18, "Alice gagne 2 PV, Bob en perd 2");
    const std::vector<magic::Evenement>& journal = partie.journal();
    const magic::Evenement& gain = journal.back();
    verifier(gain.regle == "lien_de_vie" && gain.source == "arbitre", "événement lien_de_vie de l'arbitre");
    verifier(journal[gain.cause].regle == "degats_joueur", "le gain a pour cause les dégâts");
    verifier(magic::Explicateur::explication(journal, gain.id).find("Vampire inflige 2") != std::string::npos, "la chaîne mentionne les dégâts");
}

static void testMenace() {
    magic::Partie partie = partieDeCombat({"Rodeur"}, {"Ours", "Loup"});
    const magic::ObjetId rodeur = trouver(partie, 0, "Rodeur");
    const magic::ObjetId ours = trouver(partie, 1, "Ours");
    const magic::ObjetId loup = trouver(partie, 1, "Loup");
    attaquer(partie, {rodeur});
    passerLesDeux(partie);
    verifier(partie.appliquer(1, magic::Action::declarerBloqueurs({lien(ours, magic::Cible::deObjet(rodeur))})).regle == "menace", "un seul bloqueur ne suffit pas");
    verifier(partie.appliquer(1, magic::Action::declarerBloqueurs({lien(ours, magic::Cible::deObjet(rodeur)), lien(loup, magic::Cible::deObjet(rodeur))})).accepte, "deux bloqueurs suffisent");
}

static void testVigilance() {
    magic::Partie partie = partieDeCombat({"Veilleur", "Ours"}, {});
    const magic::ObjetId veilleur = trouver(partie, 0, "Veilleur");
    const magic::ObjetId ours = trouver(partie, 0, "Ours");
    attaquer(partie, {veilleur, ours});
    verifier(!partie.etat().objets[veilleur].engage && partie.etat().objets[ours].engage, "la vigilance évite l'engagement");
}

static void testAttaquantsRefuses() {
    magic::Partie partie = partieDeCombat({"Ours", "Mur"}, {"Loup"});
    const magic::ObjetId ours = trouver(partie, 0, "Ours");
    const magic::ObjetId mur = trouver(partie, 0, "Mur");
    const magic::ObjetId loupDeBob = trouver(partie, 1, "Loup");

    verifier(attaquer(partie, {mur}).regle == "attaquant_defenseur", "Défenseur ne peut pas attaquer");
    verifier(attaquer(partie, {loupDeBob}).regle == "attaquant_pas_a_vous", "pas la créature de l'adversaire");
    verifier(attaquer(partie, {ours, ours}).regle == "attaquant_double", "pas deux fois la même");
    verifier(partie.appliquer(0, magic::Action::declarerAttaquants({lien(ours, magic::Cible::deJoueur(0))})).regle == "cible_attaque_invalide", "on n'attaque pas soi-même");
    verifier(partie.appliquer(0, magic::Action::declarerAttaquants({lien(ours, magic::Cible::deObjet(loupDeBob))})).regle == "cible_attaque_invalide", "on n'attaque pas une créature");
    verifier(partie.appliquer(1, magic::Action::declarerAttaquants({})).regle == "pas_de_declaration", "Bob ne déclare pas à la place d'Alice");
    verifier(partie.etat().declaration == magic::Declaration::Attaquants, "la déclaration est toujours attendue");
}

static void testMalDInvocationEtEngagee() {
    magic::Partie partie(decksDeCombat(), 1);
    allerEn(partie, magic::Etape::Principale1);
    const magic::ObjetId ours = mettre(partie, 0, "Ours");
    allerEn(partie, magic::Etape::DebutCombat);
    avancerEtape(partie);
    verifier(partie.etat().etape == magic::Etape::FinCombat, "la créature qui vient d'arriver ne peut pas attaquer : étape des attaquants sautée");
    (void)ours;
}

static void testPasDAttaque() {
    magic::Partie partie = partieDeCombat({"Ours"}, {"Loup"});
    magic::Resultat rien = partie.appliquer(0, magic::Action::declarerAttaquants({}));
    verifier(rien.accepte && rien.evenements[0].regle == "aucune_attaque", "Alice n'attaque pas");
    verifier(partie.etat().etape == magic::Etape::FinCombat, "sans attaquant on passe directement à la fin du combat");
    verifier(partie.etat().declaration == magic::Declaration::Aucune && partie.etat().joueurAttendu == 0, "Alice a la priorité");
}

static void testDegatsRetiresAuNettoyage() {
    magic::Partie partie = partieDeCombat({"Geant"}, {"Rat"});
    const magic::ObjetId geant = trouver(partie, 0, "Geant");
    attaquer(partie, {geant});
    passerLesDeux(partie);
    partie.appliquer(1, magic::Action::declarerBloqueurs({lien(trouver(partie, 1, "Rat"), magic::Cible::deObjet(geant))}));
    passerLesDeux(partie);
    verifier(partie.etat().objets[geant].degats == 1 && partie.etat().objets[geant].zone == magic::Zone::ChampDeBataille, "le géant survit avec 1 dégât");

    allerEn(partie, magic::Etape::Fin);
    magic::Resultat fin = avancerEtape(partie);
    verifier(partie.etat().objets[geant].degats == 0 && partie.etat().objets[geant].sourcesDeDegats.empty(), "les dégâts sont retirés au nettoyage");
    bool trouve = false;
    for (const magic::Evenement& e : fin.evenements) {
        if (e.regle == "retirer_degats" && e.parametres.at("cartes") == 1) trouve = true;
    }
    verifier(trouve, "événement retirer_degats");
}

int main() {
    testAttaqueNonBloquee();
    testBlocage();
    testBloqueursAucun();
    testVolEtPortee();
    testInitiative();
    testDoubleInitiative();
    testPietinement();
    testRepartitionChoisie();
    testRepartitionAutomatique();
    testContactMortelEtLienDeVie();
    testLienDeVie();
    testMenace();
    testVigilance();
    testAttaquantsRefuses();
    testMalDInvocationEtEngagee();
    testPasDAttaque();
    testDegatsRetiresAuNettoyage();
    return resumer();
}
