#include "Test.hpp"

#include "magic/Explicateur.hpp"

static magic::Carte creature(const std::string& nom, const std::string& force, const std::string& endurance, const std::string& motCle = "", bool legendaire = false) {
    magic::Carte carte;
    carte.nom = nom;
    carte.ligneType = legendaire ? "Legendary Creature — Test" : "Creature — Test";
    carte.force = force;
    carte.endurance = endurance;
    if (!motCle.empty()) carte.motsCles.push_back(motCle);
    return carte;
}

static std::vector<magic::Deck> decksPourLesABE(int copies = 1) {
    std::vector<magic::Carte> cartes;
    for (int i = 0; i < copies; ++i) {
        cartes.push_back(creature("Ours", "2", "2"));
        cartes.push_back(creature("Loup", "2", "2"));
        cartes.push_back(creature("Geant", "4", "4"));
        cartes.push_back(creature("Duelliste", "2", "2", "First strike"));
        cartes.push_back(creature("Serpent", "2", "2", "Deathtouch"));
        cartes.push_back(creature("Roc", "1", "1", "Indestructible"));
        cartes.push_back(creature("Neant", "0", "0"));
        cartes.push_back(creature("Heros", "3", "3", "", true));
    }
    std::vector<magic::Deck> decks(2);
    decks[0].joueur = "Alice";
    decks[1].joueur = "Bob";
    decks[0].cartes = cartes;
    decks[1].cartes = cartes;
    return decks;
}

static magic::ObjetId trouver(const magic::Partie& partie, magic::JoueurId joueur, const std::string& nom, int rang = 0) {
    for (const magic::Objet& objet : partie.etat().objets) {
        if (objet.proprietaire == joueur && objet.carte->nom == nom) {
            if (rang == 0) return objet.id;
            --rang;
        }
    }
    return magic::kAucunObjet;
}

static magic::ObjetId mettre(magic::Partie& partie, magic::JoueurId joueur, const std::string& nom, int rang = 0) {
    const magic::ObjetId id = trouver(partie, joueur, nom, rang);
    partie.modeBac(true);
    partie.appliquer(joueur, magic::Action::deplacer(id, magic::Zone::ChampDeBataille));
    partie.modeBac(false);
    return id;
}

static magic::Lien lien(magic::ObjetId de, magic::Cible vers) {
    magic::Lien l;
    l.de = de;
    l.vers = vers;
    return l;
}

static void passerLesDeux(magic::Partie& partie) {
    partie.appliquer(partie.etat().joueurAttendu, magic::Action::passerPriorite());
    partie.appliquer(partie.etat().joueurAttendu, magic::Action::passerPriorite());
}

// Alice attaque Bob avec `attaquant` ; Bob bloque avec `bloqueur` (kAucunObjet : pas de blocage) ; on s'arrête après l'étape des dégâts
static magic::Partie combat(const std::string& attaquant, const std::string& bloqueur) {
    magic::Partie partie(decksPourLesABE(), 1);
    mettre(partie, 0, attaquant);
    if (!bloqueur.empty()) mettre(partie, 1, bloqueur);
    partie.modeBac(true);
    partie.appliquer(0, magic::Action::finDuTour());
    partie.appliquer(1, magic::Action::finDuTour());
    partie.modeBac(false);
    allerEn(partie, magic::Etape::Attaquants);
    const magic::ObjetId a = trouver(partie, 0, attaquant);
    partie.appliquer(0, magic::Action::declarerAttaquants({lien(a, magic::Cible::deJoueur(1))}));
    passerLesDeux(partie);
    if (!bloqueur.empty()) partie.appliquer(1, magic::Action::declarerBloqueurs({lien(trouver(partie, 1, bloqueur), magic::Cible::deObjet(a))}));
    return partie;
}

static void testDegatsLetaux() {
    magic::Partie partie = combat("Ours", "Loup");
    passerLesDeux(partie);
    const magic::ObjetId ours = trouver(partie, 0, "Ours");
    verifier(partie.etat().objets[ours].zone == magic::Zone::Cimetiere, "l'ours meurt");
    verifier(partie.etat().objets[trouver(partie, 1, "Loup")].zone == magic::Zone::Cimetiere, "le loup meurt");

    const std::vector<magic::Evenement>& journal = partie.journal();
    int mort = -1;
    for (const magic::Evenement& e : journal) {
        if (e.regle == "mort_degats_letaux" && e.parametres.at("objet") == ours) mort = e.id;
    }
    verifier(mort >= 0 && journal[mort].source == "arbitre" && journal[mort].type == "deplacer", "mort par dégâts létaux, écrite par l'arbitre");
    verifier(journal[mort].cr == "704.5g", "règle 704.5g");
    verifier(journal[journal[mort].cause].regle == "degats_objet", "la mort a pour cause les dégâts");
    verifier(magic::Explicateur::explication(journal, mort).find("Loup inflige 2 dégât(s) à Ours. → Ours est détruit") != std::string::npos,
             "chaîne : " + magic::Explicateur::explication(journal, mort));
}

static void testInitiativeComplete() {
    magic::Partie partie = combat("Duelliste", "Ours");
    passerLesDeux(partie);
    verifier(partie.etat().etape == magic::Etape::DegatsInitiative, "étape d'initiative");
    verifier(partie.etat().objets[trouver(partie, 1, "Ours")].zone == magic::Zone::Cimetiere, "l'ours meurt avant de frapper");
    passerLesDeux(partie);
    verifier(partie.etat().objets[trouver(partie, 0, "Duelliste")].degats == 0, "le duelliste n'a reçu aucun dégât");
}

static void testContactMortel() {
    magic::Partie partie = combat("Serpent", "Geant");
    passerLesDeux(partie);
    const magic::ObjetId geant = trouver(partie, 1, "Geant");
    verifier(partie.etat().objets[geant].degats == 2 && partie.etat().objets[geant].zone == magic::Zone::Cimetiere, "le géant meurt de 2 dégâts d'un contact mortel");
    bool contact = false;
    for (const magic::Evenement& e : partie.journal()) {
        if (e.regle == "mort_contact_mortel") contact = true;
    }
    verifier(contact, "événement mort_contact_mortel");
    verifier(partie.etat().objets[trouver(partie, 0, "Serpent")].zone == magic::Zone::Cimetiere, "le serpent meurt de 4 dégâts");
}

static void testIndestructible() {
    magic::Partie partie = combat("Roc", "Geant");
    passerLesDeux(partie);
    const magic::ObjetId roc = trouver(partie, 0, "Roc");
    verifier(partie.etat().objets[roc].degats == 4 && partie.etat().objets[roc].zone == magic::Zone::ChampDeBataille, "un permanent indestructible survit aux dégâts létaux");
}

static void testEnduranceNulle() {
    magic::Partie partie(decksPourLesABE(), 1);
    const magic::ObjetId neant = mettre(partie, 0, "Neant");
    verifier(partie.etat().objets[neant].zone == magic::Zone::Cimetiere, "une créature 0/0 meurt dès qu'elle arrive");
    bool trouve = false;
    for (const magic::Evenement& e : partie.journal()) {
        if (e.regle == "mort_endurance_nulle" && e.cr == "704.5f") trouve = true;
    }
    verifier(trouve, "événement mort_endurance_nulle");
}

static void testVieNulle() {
    magic::Partie partie(decksPourLesABE(), 1);
    partie.modeBac(true);
    magic::Resultat resultat = partie.appliquer(0, magic::Action::changerVie(1, -20));
    partie.modeBac(false);
    verifier(resultat.accepte && resultat.partieTerminee && resultat.vainqueur == 0, "Bob tombe à 0 : Alice gagne");
    verifier(partie.etat().joueurs[1].statut == magic::StatutJoueur::Perdu && partie.etat().joueurs[0].statut == magic::StatutJoueur::EnJeu, "statuts");
    verifier(resultat.evenements.size() == 3 && resultat.evenements[1].regle == "perte_vie" && resultat.evenements[2].regle == "victoire", "changer_vie, perte_vie, victoire");
    verifier(resultat.evenements[1].cause == resultat.evenements[0].id, "la perte a pour cause le changement de vie");
    verifier(resultat.evenements[2].texte == "Alice gagne la partie.", "phrase : " + resultat.evenements[2].texte);

    magic::Resultat apres = partie.appliquer(0, magic::Action::passerPriorite());
    verifier(!apres.accepte && apres.regle == "partie_terminee" && apres.partieTerminee, "plus aucune action une fois la partie finie");
    partie.modeBac(true);
    verifier(partie.appliquer(0, magic::Action::piocher()).regle == "partie_terminee", "même en bac à sable");
}

static void testPartieNulle() {
    magic::Partie partie(decksPourLesABE(), 1);
    partie.modeBac(true);
    partie.appliquer(0, magic::Action::changerVie(0, -20));
    verifier(partie.etat().partieTerminee && partie.etat().vainqueur == 1, "Alice tombe à 0 : Bob gagne");

    magic::Partie nulle(decksPourLesABE(), 1);
    magic::Etat& etat = const_cast<magic::Etat&>(nulle.etat());
    etat.joueurs[0].vie = 0;
    etat.joueurs[1].vie = 0;
    nulle.modeBac(true);
    nulle.appliquer(0, magic::Action::changerVie(0, 0));
    verifier(nulle.etat().partieTerminee && nulle.etat().vainqueur == -1, "les deux joueurs à 0 : partie nulle");
    verifier(nulle.journal().back().regle == "partie_nulle", "événement partie_nulle");
}

static void testPiocheDansUneBibliothequeVide() {
    magic::Partie partie(decksPourLesABE(), 1);
    partie.modeBac(true);
    for (int i = 0; i < 2; ++i) partie.appliquer(0, magic::Action::piocher());
    partie.modeBac(false);
    verifier(partie.etat().partieTerminee, "Alice a pioché dans une bibliothèque vide");

    const std::vector<magic::Evenement>& journal = partie.journal();
    verifier(journal[journal.size() - 2].regle == "perte_pioche" && journal.back().regle == "victoire", "perte_pioche puis victoire de Bob");
    verifier(journal[journal.size() - 2].cause >= 0 && journal[journal[journal.size() - 2].cause].regle == "pioche_vide", "la perte a pour cause la pioche à vide");
    verifier(partie.etat().vainqueur == 1, "Bob gagne");
}

static void testAbandon() {
    magic::Partie partie(decksPourLesABE(), 1);
    partie.appliquer(0, magic::Action::passerPriorite());
    verifier(partie.etat().joueurAttendu == 1, "Bob a la priorité");
    magic::Resultat abandon = partie.appliquer(0, magic::Action::abandonner());
    verifier(abandon.accepte && abandon.partieTerminee && abandon.vainqueur == 1, "Alice abandonne en dehors de sa priorité : Bob gagne");
    verifier(abandon.evenements[0].regle == "abandon" && abandon.evenements[0].texte == "Alice abandonne la partie.", "événement abandon");
}

static void testRegleDesLegendes() {
    magic::Partie partie(decksPourLesABE(2), 1);
    const magic::ObjetId premier = mettre(partie, 0, "Heros", 0);
    mettre(partie, 1, "Heros", 0);
    verifier(!partie.etat().choix.actif, "deux légendes de contrôleurs différents ne posent pas de problème");

    const magic::ObjetId second = mettre(partie, 0, "Heros", 1);
    verifier(partie.etat().choix.actif && partie.etat().choix.genre == magic::GenreChoix::Legende && partie.etat().choix.joueur == 0, "Alice doit choisir la légende à garder");
    verifier(partie.etat().choix.options.size() == 2 && partie.etat().joueurAttendu == 0, "deux options");
    verifier(partie.appliquer(1, magic::Action::choisir({premier})).regle == "pas_a_vous_de_choisir", "ce n'est pas à Bob de choisir");
    verifier(partie.appliquer(0, magic::Action::choisir({})).regle == "choix_nombre", "il faut en garder une");

    magic::Resultat fait = partie.appliquer(0, magic::Action::choisir({second}));
    verifier(fait.accepte, "choix accepté");
    verifier(partie.etat().objets[second].zone == magic::Zone::ChampDeBataille && partie.etat().objets[premier].zone == magic::Zone::Cimetiere, "la légende gardée reste, l'autre meurt");
    verifier(fait.evenements.back().regle == "regle_des_legendes" && fait.evenements.back().source == "arbitre", "événement regle_des_legendes");
    verifier(!partie.etat().choix.actif, "plus de choix en attente");
}

static void testPartieJusquALaVictoire() {
    magic::Partie partie(decksPourLesABE(5), 1);
    const magic::ObjetId geant = mettre(partie, 0, "Geant");
    int attaques = 0;
    while (!partie.etat().partieTerminee && attaques < 10) {
        allerEn(partie, magic::Etape::Attaquants);
        partie.appliquer(0, magic::Action::declarerAttaquants({lien(geant, magic::Cible::deJoueur(1))}));
        passerLesDeux(partie);
        passerLesDeux(partie);
        ++attaques;
    }
    verifier(attaques == 5 && partie.etat().partieTerminee && partie.etat().vainqueur == 0, "5 attaques de 4 dégâts : Alice gagne");
    verifier(partie.etat().tour == 11 && partie.etat().joueurs[1].vie == 0, "au tour 11, Bob est à 0 PV");
    verifier(partie.journal().back().regle == "victoire", "le journal se termine par la victoire");
}

int main() {
    testDegatsLetaux();
    testInitiativeComplete();
    testContactMortel();
    testIndestructible();
    testEnduranceNulle();
    testVieNulle();
    testPartieNulle();
    testPiocheDansUneBibliothequeVide();
    testAbandon();
    testRegleDesLegendes();
    testPartieJusquALaVictoire();
    return resumer();
}
