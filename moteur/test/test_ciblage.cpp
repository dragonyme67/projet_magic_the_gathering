#include "Test.hpp"

#include "magic/Ciblage.hpp"

static magic::Carte creer(const std::string& nom, const std::string& type, const std::string& cout, const std::string& texte = "") {
    magic::Carte carte;
    carte.nom = nom;
    carte.ligneType = type;
    carte.coutMana = cout;
    carte.texteOracle = texte;
    if (type.substr(0, 8) == "Creature") {
        carte.force = "2";
        carte.endurance = "2";
    }
    return carte;
}

static std::vector<magic::Deck> decksDeCiblage() {
    std::vector<magic::Carte> cartes;
    cartes.push_back(creer("Montagne", "Basic Land — Mountain", "", "({T}: Add {R}.)"));
    cartes.push_back(creer("Montagne", "Basic Land — Mountain", "", "({T}: Add {R}.)"));
    cartes.push_back(creer("Ours", "Creature — Bear", "{1}{G}"));
    cartes.push_back(creer("Loup", "Creature — Wolf", "{1}{G}"));
    cartes.push_back(creer("Foudre", "Instant", "{R}", "Foudre deals 3 damage to any target."));
    cartes.push_back(creer("Exécution", "Instant", "{R}", "Destroy target creature an opponent controls."));
    cartes.push_back(creer("Transe", "Sorcery", "{R}", "Target player draws two cards."));
    cartes.push_back(creer("Choix", "Instant", "{R}", "Choose one —\n• Target player gains 3 life.\n• Destroy target creature."));
    cartes.push_back(creer("Aura de force", "Enchantment — Aura", "{R}", "Enchant creature\nEnchanted creature gets +2/+2."));
    cartes.push_back(creer("Cuirasse", "Creature — Bear", "{G}", "Hexproof"));
    magic::Carte furtif = creer("Furtif", "Creature — Rogue", "{G}", "Hexproof");
    furtif.motsCles.push_back("Hexproof");
    cartes.push_back(furtif);

    std::vector<magic::Deck> decks(2);
    decks[0].joueur = "Alice";
    decks[1].joueur = "Bob";
    decks[0].cartes = cartes;
    decks[1].cartes = cartes;
    return decks;
}

static magic::ObjetId mettre(magic::Partie& partie, magic::JoueurId joueur, const std::string& nom, magic::Zone zone) {
    magic::ObjetId id = magic::kAucunObjet;
    for (const magic::Objet& objet : partie.etat().objets) {
        if (id == magic::kAucunObjet && objet.proprietaire == joueur && objet.carte->nom == nom && objet.zone != zone) id = objet.id;
    }
    if (id == magic::kAucunObjet) {
        for (const magic::Objet& objet : partie.etat().objets) {
            if (objet.proprietaire == joueur && objet.carte->nom == nom) id = objet.id;
        }
    }
    partie.modeBac(true);
    partie.appliquer(joueur, magic::Action::deplacer(id, zone));
    partie.modeBac(false);
    return id;
}

static void produire(magic::Partie& partie, magic::JoueurId joueur, int nombre) {
    int fait = 0;
    for (const magic::Objet& objet : partie.etat().objets) {
        if (fait < nombre && objet.proprietaire == joueur && objet.carte->nom == "Montagne" && objet.zone == magic::Zone::ChampDeBataille && !objet.engage) {
            partie.appliquer(joueur, magic::Action::activerCapaciteMana(objet.id));
            ++fait;
        }
    }
}

static magic::Partie partieEnPrincipale() {
    magic::Partie partie(decksDeCiblage(), 1);
    allerEn(partie, magic::Etape::Principale1);
    for (int i = 0; i < 2; ++i) mettre(partie, 0, "Montagne", magic::Zone::ChampDeBataille);
    return partie;
}

static magic::Action lancer(magic::ObjetId objet, const std::vector<magic::Cible>& cibles, int mode = 0) {
    magic::Action action = magic::Action::lancerSort(objet);
    action.cibles = cibles;
    action.mode = mode;
    return action;
}

static void testLecturesDesCibles() {
    magic::Carte foudre = creer("Foudre", "Instant", "{R}", "Foudre deals 3 damage to any target.");
    verifier(magic::lireExigences(foudre, 0).size() == 1 && magic::lireExigences(foudre, 0)[0].genres.size() == 3, "any target : 3 genres");

    magic::Carte execution = creer("E", "Instant", "{R}", "Destroy target creature an opponent controls.");
    verifier(magic::lireExigences(execution, 0)[0].controleur == 2, "une créature d'un adversaire");

    magic::Carte deux = creer("D", "Sorcery", "{R}", "Target creature you control fights target creature you don't control.");
    verifier(magic::lireExigences(deux, 0).size() == 2, "deux cibles");

    magic::Carte aura = creer("A", "Enchantment — Aura", "{R}", "Enchant creature\nEnchanted creature gets +2/+2.");
    verifier(magic::lireExigences(aura, 0).size() == 1, "une aura vise une créature");

    magic::Carte creature = creer("C", "Creature — Bear", "{G}", "When this creature enters, destroy target creature.");
    verifier(magic::lireExigences(creature, 0).empty(), "une créature n'impose pas de cible à l'annonce");

    magic::Carte inconnue = creer("I", "Instant", "{R}", "Counter target spell unless its controller pays {2}.");
    verifier(magic::lireExigences(inconnue, 0).size() == 1, "target spell est lu");
    magic::Carte etrange = creer("E", "Instant", "{R}", "Exile target nonblue thing.");
    verifier(magic::lireExigences(etrange, 0).empty(), "une formule inconnue n'impose rien");

    magic::Carte choix = creer("Choix", "Instant", "{R}", "Choose one —\n• Target player gains 3 life.\n• Destroy target creature.");
    verifier(magic::nombreDeModes(choix) == 2, "deux modes");
    verifier(magic::lireExigences(choix, 0)[0].genres[0] == magic::GenreCible::Joueur, "mode 0 : un joueur");
    verifier(magic::lireExigences(choix, 1)[0].genres[0] == magic::GenreCible::Creature, "mode 1 : une créature");
}

static void testCiblesPossibles() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId foudre = mettre(partie, 0, "Foudre", magic::Zone::Main);
    const magic::ObjetId execution = mettre(partie, 0, "Exécution", magic::Zone::Main);
    const magic::ObjetId ours = mettre(partie, 0, "Ours", magic::Zone::ChampDeBataille);
    const magic::ObjetId loup = mettre(partie, 1, "Loup", magic::Zone::ChampDeBataille);
    const magic::ObjetId furtif = mettre(partie, 1, "Furtif", magic::Zone::ChampDeBataille);

    const std::vector<std::vector<magic::Cible>> tout = partie.ciblesPossibles(0, foudre, 0);
    verifier(tout.size() == 1 && tout[0].size() == 4, "any target : 2 joueurs, l'ours, le loup (pas le furtif)");
    const std::vector<std::vector<magic::Cible>> adverses = partie.ciblesPossibles(0, execution, 0);
    verifier(adverses[0].size() == 1 && adverses[0][0].id == loup && !adverses[0][0].joueur, "seul le loup adverse est visé");
    (void)ours;
    (void)furtif;
}

static void testLancerAvecCibles() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId foudre = mettre(partie, 0, "Foudre", magic::Zone::Main);
    const magic::ObjetId execution = mettre(partie, 0, "Exécution", magic::Zone::Main);
    const magic::ObjetId ours = mettre(partie, 0, "Ours", magic::Zone::ChampDeBataille);
    const magic::ObjetId loup = mettre(partie, 1, "Loup", magic::Zone::ChampDeBataille);
    const magic::ObjetId furtif = mettre(partie, 1, "Furtif", magic::Zone::ChampDeBataille);
    produire(partie, 0, 2);

    magic::Resultat sans = partie.appliquer(0, lancer(foudre, {}));
    verifier(sans.regle == "nombre_de_cibles" && sans.parametres.at("attendu") == 1 && sans.parametres.at("donne") == 0, "une cible manque");
    verifier(partie.appliquer(0, lancer(execution, {magic::Cible::deObjet(ours)})).regle == "cible_illegale", "sa propre créature n'est pas légale");
    verifier(partie.appliquer(0, lancer(execution, {magic::Cible::deJoueur(1)})).regle == "cible_illegale", "un joueur n'est pas une créature");
    verifier(partie.appliquer(0, lancer(foudre, {magic::Cible::deObjet(furtif)})).regle == "cible_illegale", "la créature avec Hexproof de l'adversaire n'est pas visable");
    verifier(partie.appliquer(0, lancer(foudre, {magic::Cible::deObjet(999)})).regle == "cible_illegale", "objet inconnu");
    verifier(partie.appliquer(0, lancer(foudre, {magic::Cible::deJoueur(1)}, 1)).regle == "mode_invalide", "pas de mode sur ce sort");

    magic::Resultat ok = partie.appliquer(0, lancer(execution, {magic::Cible::deObjet(loup)}));
    verifier(ok.accepte, "l'exécution vise le loup");
    verifier(ok.evenements.size() == 4 && ok.evenements[2].regle == "cibler_objet", "événement cibler_objet");
    verifier(ok.evenements[2].cause == ok.evenements[0].id, "la cible a pour cause le lancement");
    verifier(ok.evenements[2].texte == "Exécution cible Loup.", "phrase : " + ok.evenements[2].texte);
    verifier(partie.etat().pile.back().cibles.size() == 1 && partie.etat().pile.back().cibles[0].id == loup, "la cible est notée sur la pile");

    magic::Resultat joueur = partie.appliquer(0, lancer(foudre, {magic::Cible::deJoueur(1)}));
    verifier(joueur.accepte && joueur.evenements[2].regle == "cibler_joueur" && joueur.evenements[2].texte == "Foudre cible Bob.", "cibler un joueur : " + joueur.evenements[2].texte);
}

static void testCibleDisparue() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId execution = mettre(partie, 0, "Exécution", magic::Zone::Main);
    const magic::ObjetId loup = mettre(partie, 1, "Loup", magic::Zone::ChampDeBataille);
    produire(partie, 0, 1);
    partie.appliquer(0, lancer(execution, {magic::Cible::deObjet(loup)}));

    mettre(partie, 1, "Loup", magic::Zone::Cimetiere);
    partie.appliquer(0, magic::Action::passerPriorite());
    magic::Resultat resolution = partie.appliquer(1, magic::Action::passerPriorite());
    bool echec = false;
    for (const magic::Evenement& e : resolution.evenements) {
        if (e.regle == "echec_cible" && e.source == "arbitre") echec = true;
    }
    verifier(echec, "événement echec_cible");
    verifier(partie.etat().objets[execution].zone == magic::Zone::Cimetiere, "le sort va au cimetière");
    verifier(partie.etat().pile.empty(), "la pile est vide");
}

static void testAuraSansCible() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId aura = mettre(partie, 0, "Aura de force", magic::Zone::Main);
    const magic::ObjetId ours = mettre(partie, 0, "Ours", magic::Zone::ChampDeBataille);
    produire(partie, 0, 1);
    partie.appliquer(0, lancer(aura, {magic::Cible::deObjet(ours)}));

    mettre(partie, 0, "Ours", magic::Zone::Cimetiere);
    partie.appliquer(0, magic::Action::passerPriorite());
    partie.appliquer(1, magic::Action::passerPriorite());
    verifier(partie.etat().objets[aura].zone == magic::Zone::Cimetiere, "une aura sans cible légale va au cimetière au lieu d'entrer en jeu");
}

static void testModes() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId choix = mettre(partie, 0, "Choix", magic::Zone::Main);
    const magic::ObjetId loup = mettre(partie, 1, "Loup", magic::Zone::ChampDeBataille);
    produire(partie, 0, 2);

    verifier(partie.appliquer(0, lancer(choix, {magic::Cible::deJoueur(0)}, 2)).regle == "mode_invalide", "le mode 2 n'existe pas");
    verifier(partie.appliquer(0, lancer(choix, {magic::Cible::deObjet(loup)}, 0)).regle == "cible_illegale", "mode 0 : une créature n'est pas un joueur");
    verifier(partie.appliquer(0, lancer(choix, {magic::Cible::deObjet(loup)}, 1)).accepte, "mode 1 : détruire une créature");
}

int main() {
    testLecturesDesCibles();
    testCiblesPossibles();
    testLancerAvecCibles();
    testCibleDisparue();
    testAuraSansCible();
    testModes();
    return resumer();
}
