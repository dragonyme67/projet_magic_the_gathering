#include "Test.hpp"

static const int kRouge = static_cast<int>(magic::Mana::Rouge);
static const int kBlanc = static_cast<int>(magic::Mana::Blanc);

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

static std::vector<magic::Deck> decksDeSorts() {
    std::vector<magic::Carte> cartes;
    const magic::Carte montagne = creer("Montagne", "Basic Land — Mountain", "", "({T}: Add {R}.)");
    cartes.push_back(montagne);
    cartes.push_back(montagne);
    cartes.push_back(montagne);
    cartes.push_back(creer("Plaine", "Basic Land — Plains", "", "({T}: Add {W}.)"));
    cartes.push_back(creer("Ours", "Creature — Bear", "{2}{R}"));
    cartes.push_back(creer("Eclair", "Instant", "{R}"));
    cartes.push_back(creer("Rituel", "Sorcery", "{1}{R}"));
    cartes.push_back(creer("ExplosionX", "Instant", "{X}{R}"));
    magic::Carte elfe = creer("Elfe", "Creature — Elf Druid", "{G}", "{T}: Add {G}.");
    cartes.push_back(elfe);
    magic::Carte rapide = creer("Rapide", "Creature — Elf Druid", "{G}", "Haste\n{T}: Add {G}.");
    rapide.motsCles.push_back("Haste");
    cartes.push_back(rapide);
    magic::Carte eclaireur = creer("Eclaireur", "Creature — Scout", "{1}{R}");
    eclaireur.motsCles.push_back("Flash");
    cartes.push_back(eclaireur);
    cartes.push_back(creer("Bibelot", "Artifact", "{1}"));
    magic::Carte serpent = creer("Serpent", "Creature — Serpent", "{3}{U}", "Affinity for artifacts");
    serpent.motsCles.push_back("Affinity");
    cartes.push_back(serpent);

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

// bac à sable : la carte arrive dans la zone voulue
static magic::ObjetId mettre(magic::Partie& partie, magic::JoueurId joueur, const std::string& nom, magic::Zone zone) {
    magic::ObjetId id = magic::kAucunObjet;
    for (const magic::Objet& objet : partie.etat().objets) {
        if (id == magic::kAucunObjet && objet.proprietaire == joueur && objet.carte->nom == nom && objet.zone != zone) id = objet.id;
    }
    if (id == magic::kAucunObjet) return trouver(partie, joueur, nom);
    partie.modeBac(true);
    partie.appliquer(joueur, magic::Action::deplacer(id, zone));
    partie.modeBac(false);
    return id;
}

// le joueur engage ses terrains en jeu et obtient du mana
static void produire(magic::Partie& partie, magic::JoueurId joueur, const std::string& nom, int nombre) {
    int fait = 0;
    for (const magic::Objet& objet : partie.etat().objets) {
        if (fait == nombre) return;
        if (objet.proprietaire == joueur && objet.carte->nom == nom && objet.zone == magic::Zone::ChampDeBataille && !objet.engage) {
            partie.appliquer(joueur, magic::Action::activerCapaciteMana(objet.id));
            ++fait;
        }
    }
}

static magic::Partie partieEnPrincipale() {
    magic::Partie partie(decksDeSorts(), 1);
    allerEn(partie, magic::Etape::Principale1);
    return partie;
}

static void testLancerUneCreature() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId ours = mettre(partie, 0, "Ours", magic::Zone::Main);
    for (int i = 0; i < 3; ++i) mettre(partie, 0, "Montagne", magic::Zone::ChampDeBataille);
    mettre(partie, 0, "Plaine", magic::Zone::ChampDeBataille);
    produire(partie, 0, "Montagne", 2);
    produire(partie, 0, "Plaine", 1);

    magic::Resultat lancer = partie.appliquer(0, magic::Action::lancerSort(ours));
    verifier(lancer.accepte, "lancer l'ours avec R R W");
    verifier(lancer.evenements.size() == 3 && lancer.evenements[0].regle == "lancer_sort" && lancer.evenements[1].regle == "empiler" && lancer.evenements[2].regle == "payer_mana", "lancer_sort, empiler, payer_mana");
    verifier(lancer.evenements[1].cause == lancer.evenements[0].id && lancer.evenements[2].cause == lancer.evenements[0].id, "l'empilement et le paiement ont pour cause le lancement");
    verifier(lancer.evenements[2].parametres.at("total") == 3 && lancer.evenements[2].parametres.at("R") == 2 && lancer.evenements[2].parametres.at("W") == 1, "paramètres du paiement");
    verifier(lancer.evenements[2].texte == "Alice paie 3 mana pour Ours.", "phrase : " + lancer.evenements[2].texte);
    verifier(partie.etat().joueurs[0].reserve[kRouge] == 0 && partie.etat().joueurs[0].reserve[kBlanc] == 0, "la réserve est vide");
    verifier(partie.etat().pile.size() == 1 && partie.etat().objets[ours].zone == magic::Zone::Pile, "l'ours est sur la pile");
    verifier(partie.etat().joueurAttendu == 0, "Alice garde la priorité");

    partie.appliquer(0, magic::Action::passerPriorite());
    partie.appliquer(1, magic::Action::passerPriorite());
    verifier(partie.etat().objets[ours].zone == magic::Zone::ChampDeBataille, "l'ours entre en jeu à la résolution");
    verifier(partie.etat().objets[ours].entreEnJeuAuTour == 1 && partie.etat().objets[ours].controleur == 0, "tour d'arrivée et contrôleur notés");
}

static void testManaInsuffisant() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId ours = mettre(partie, 0, "Ours", magic::Zone::Main);
    mettre(partie, 0, "Montagne", magic::Zone::ChampDeBataille);
    produire(partie, 0, "Montagne", 1);

    magic::Resultat refus = partie.appliquer(0, magic::Action::lancerSort(ours));
    verifier(!refus.accepte && refus.regle == "mana_insuffisant", "un seul mana pour {2}{R}");
    verifier(refus.parametres.at("manque") == 2, "il manque 2 mana");
    verifier(refus.refus == "Mana insuffisant : il manque 2 mana.", "texte : " + refus.refus);
    verifier(partie.etat().objets[ours].zone == magic::Zone::Main && partie.etat().pile.empty(), "rien n'a bougé");
    verifier(partie.etat().joueurs[0].reserve[kRouge] == 1, "la réserve est intacte");
}

static void testTiming() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId rituel = mettre(partie, 0, "Rituel", magic::Zone::Main);
    const magic::ObjetId eclair = mettre(partie, 0, "Eclair", magic::Zone::Main);
    const magic::ObjetId eclaireur = mettre(partie, 0, "Eclaireur", magic::Zone::Main);
    for (int i = 0; i < 3; ++i) mettre(partie, 0, "Montagne", magic::Zone::ChampDeBataille);
    const magic::ObjetId terrain = mettre(partie, 0, "Plaine", magic::Zone::Main);
    produire(partie, 0, "Montagne", 3);

    verifier(partie.appliquer(0, magic::Action::lancerSort(terrain)).regle == "sort_est_un_terrain", "un terrain ne se lance pas");
    verifier(partie.appliquer(0, magic::Action::lancerSort(trouver(partie, 0, "Elfe"))).regle == "sort_pas_en_main", "une carte de la bibliothèque ne se lance pas");

    verifier(partie.appliquer(0, magic::Action::lancerSort(eclair)).accepte, "un éphémère se lance en phase principale");
    magic::Resultat pileNonVide = partie.appliquer(0, magic::Action::lancerSort(rituel));
    verifier(pileNonVide.regle == "sort_timing", "un rituel ne se lance pas avec la pile non vide");
    verifier(partie.appliquer(0, magic::Action::lancerSort(eclaireur)).accepte, "une créature avec Flash se lance avec la pile non vide");

    partie.appliquer(0, magic::Action::passerPriorite());
    partie.appliquer(1, magic::Action::passerPriorite());
    partie.appliquer(0, magic::Action::passerPriorite());
    partie.appliquer(1, magic::Action::passerPriorite());
    verifier(partie.etat().pile.empty(), "la pile est résolue");
    produire(partie, 0, "Montagne", 1);
    verifier(partie.appliquer(0, magic::Action::lancerSort(rituel)).regle == "mana_insuffisant", "un seul mana pour {1}{R}");

    partie.appliquer(0, magic::Action::passerPriorite());
    partie.appliquer(1, magic::Action::passerPriorite());
    verifier(partie.etat().etape == magic::Etape::DebutCombat, "début du combat");
    verifier(partie.appliquer(0, magic::Action::lancerSort(rituel)).regle == "sort_timing", "un rituel ne se lance pas hors phase principale");
}

static void testEphemereDansLaPhaseDeBob() {
    magic::Partie partie(decksDeSorts(), 1);
    const magic::ObjetId rituel = mettre(partie, 1, "Rituel", magic::Zone::Main);
    const magic::ObjetId eclair = mettre(partie, 1, "Eclair", magic::Zone::Main);
    mettre(partie, 1, "Montagne", magic::Zone::ChampDeBataille);
    mettre(partie, 1, "Montagne", magic::Zone::ChampDeBataille);

    partie.appliquer(0, magic::Action::passerPriorite());
    verifier(partie.etat().joueurAttendu == 1, "Bob a la priorité à l'entretien d'Alice");
    produire(partie, 1, "Montagne", 2);
    const magic::Resultat r = partie.appliquer(1, magic::Action::lancerSort(rituel));
    verifier(r.regle == "sort_timing", "Bob ne lance pas de rituel pendant le tour d'Alice : " + r.regle);
    magic::Resultat reponse = partie.appliquer(1, magic::Action::lancerSort(eclair));
    verifier(reponse.accepte, "Bob lance un éphémère à l'entretien d'Alice");
    verifier(partie.etat().joueurAttendu == 1 && partie.etat().pile.size() == 1, "il garde la priorité");
}

static void testReponseEtOrdreDeResolution() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId ours = mettre(partie, 0, "Ours", magic::Zone::Main);
    for (int i = 0; i < 3; ++i) mettre(partie, 0, "Montagne", magic::Zone::ChampDeBataille);
    produire(partie, 0, "Montagne", 3);
    const magic::ObjetId eclair = mettre(partie, 1, "Eclair", magic::Zone::Main);
    mettre(partie, 1, "Montagne", magic::Zone::ChampDeBataille);

    partie.appliquer(0, magic::Action::lancerSort(ours));
    partie.appliquer(0, magic::Action::passerPriorite());
    verifier(partie.etat().joueurAttendu == 1, "Bob peut répondre");
    produire(partie, 1, "Montagne", 1);
    verifier(partie.appliquer(1, magic::Action::lancerSort(eclair)).accepte, "Bob répond par un éphémère");
    verifier(partie.etat().pile.size() == 2 && partie.etat().pile.back().source == eclair, "l'éphémère est au sommet");

    partie.appliquer(1, magic::Action::passerPriorite());
    partie.appliquer(0, magic::Action::passerPriorite());
    verifier(partie.etat().objets[eclair].zone == magic::Zone::Cimetiere && partie.etat().objets[ours].zone == magic::Zone::Pile, "l'éphémère se résout le premier");
    partie.appliquer(0, magic::Action::passerPriorite());
    partie.appliquer(1, magic::Action::passerPriorite());
    verifier(partie.etat().objets[ours].zone == magic::Zone::ChampDeBataille, "puis l'ours");
}

static void testValeurDeX() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId explosion = mettre(partie, 0, "ExplosionX", magic::Zone::Main);
    const magic::ObjetId ours = mettre(partie, 0, "Ours", magic::Zone::Main);
    for (int i = 0; i < 3; ++i) mettre(partie, 0, "Montagne", magic::Zone::ChampDeBataille);
    produire(partie, 0, "Montagne", 3);

    verifier(partie.appliquer(0, magic::Action::lancerSort(explosion, 3)).regle == "mana_insuffisant", "X = 3 coûte 4 mana");
    verifier(partie.appliquer(0, magic::Action::lancerSort(explosion, -1)).regle == "x_invalide", "X négatif");
    verifier(partie.appliquer(0, magic::Action::lancerSort(ours, 1)).regle == "x_invalide", "X sur un sort sans {X}");
    magic::Resultat ok = partie.appliquer(0, magic::Action::lancerSort(explosion, 2));
    verifier(ok.accepte && ok.evenements[2].parametres.at("total") == 3, "X = 2 coûte 3 mana");
    verifier(partie.etat().pile.back().x == 2, "la valeur de X est notée sur la pile");
}

static void testPaiementChoisi() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId eclaireur = mettre(partie, 0, "Eclaireur", magic::Zone::Main);
    for (int i = 0; i < 2; ++i) mettre(partie, 0, "Montagne", magic::Zone::ChampDeBataille);
    mettre(partie, 0, "Plaine", magic::Zone::ChampDeBataille);
    produire(partie, 0, "Montagne", 2);
    produire(partie, 0, "Plaine", 1);

    magic::Action action = magic::Action::lancerSort(eclaireur);
    action.paiement = std::vector<int>(magic::kNbMana, 0);
    action.paiement[kBlanc] = 1;
    verifier(partie.appliquer(0, action).regle == "paiement_invalide", "W seul ne couvre pas {1}{R}");
    action.paiement[kBlanc] = 0;
    action.paiement[kRouge] = 3;
    verifier(partie.appliquer(0, action).regle == "paiement_invalide", "3 rouges : plus que la réserve");
    action.paiement[kRouge] = 1;
    action.paiement[kBlanc] = 1;
    verifier(partie.appliquer(0, action).accepte, "R + W paient {1}{R}");
    verifier(partie.etat().joueurs[0].reserve[kRouge] == 1 && partie.etat().joueurs[0].reserve[kBlanc] == 0, "il reste un rouge");
}

static void testMalDInvocation() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId elfe = mettre(partie, 0, "Elfe", magic::Zone::ChampDeBataille);
    const magic::ObjetId rapide = mettre(partie, 0, "Rapide", magic::Zone::ChampDeBataille);

    verifier(partie.appliquer(0, magic::Action::activerCapaciteMana(elfe)).regle == "mana_mal_d_invocation", "pas de {T} le tour où elle arrive");
    verifier(partie.appliquer(0, magic::Action::activerCapaciteMana(rapide)).accepte, "la célérité permet de s'engager tout de suite");

    partie.modeBac(true);
    partie.appliquer(0, magic::Action::finDuTour());
    partie.appliquer(1, magic::Action::finDuTour());
    partie.modeBac(false);
    allerEn(partie, magic::Etape::Principale1);
    verifier(partie.etat().tour == 3, "tour 3");
    verifier(partie.appliquer(0, magic::Action::activerCapaciteMana(elfe)).accepte, "au tour suivant de son contrôleur, elle peut s'engager");
}

static void testAffinite() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId serpent = mettre(partie, 0, "Serpent", magic::Zone::Main);
    mettre(partie, 0, "Bibelot", magic::Zone::ChampDeBataille);
    for (int i = 0; i < 3; ++i) mettre(partie, 0, "Montagne", magic::Zone::ChampDeBataille);
    produire(partie, 0, "Montagne", 3);

    magic::Resultat refus = partie.appliquer(0, magic::Action::lancerSort(serpent));
    verifier(refus.regle == "mana_insuffisant" && refus.parametres.at("manque") == 1, "{3}{U} moins 1 pour 1 artefact : il manque le bleu");
}

int main() {
    testLancerUneCreature();
    testManaInsuffisant();
    testTiming();
    testEphemereDansLaPhaseDeBob();
    testReponseEtOrdreDeResolution();
    testValeurDeX();
    testPaiementChoisi();
    testMalDInvocation();
    testAffinite();
    return resumer();
}
