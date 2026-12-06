#include "Test.hpp"

#include "magic/Capacite.hpp"
#include "magic/Explicateur.hpp"
#include "magic/Script.hpp"
#include "Tools.hpp"

static const int kRouge = static_cast<int>(magic::Mana::Rouge);

static magic::Carte creer(const std::string& nom, const std::string& type, const std::string& cout, const std::string& texte, const std::string& force = "", const std::string& endurance = "") {
    magic::Carte carte;
    carte.nom = nom;
    carte.ligneType = type;
    carte.coutMana = cout;
    carte.texteOracle = texte;
    carte.force = force;
    carte.endurance = endurance;
    return carte;
}

// +2/+2 jusqu'à la fin du tour sur la cible
class Gonfleur : public magic::ScriptCarte {
public:
    void resoudre(const magic::Etat&, const magic::ElementPile& element, magic::Effets& fx) override {
        magic::EffetContinu effet;
        effet.source = element.source;
        effet.cible = element.cibles[0].id;
        effet.force = 2;
        effet.endurance = 2;
        effet.duree = magic::DureeEffet::FinDuTour;
        fx.ajouterEffet(effet);
    }
};

// les autres créatures de son contrôleur gagnent +1/+1 tant qu'il est en jeu
class Seigneur : public magic::ScriptCarte {
public:
    void resoudre(const magic::Etat&, const magic::ElementPile&, magic::Effets&) override {}
    void entreEnJeu(const magic::Etat&, magic::ObjetId objet, magic::Effets& fx) override {
        magic::EffetContinu effet;
        effet.source = objet;
        effet.portee = magic::PorteeEffet::AutresCreaturesDuControleur;
        effet.duree = magic::DureeEffet::TantQueSource;
        effet.force = 1;
        effet.endurance = 1;
        fx.ajouterEffet(effet);
    }
};

// « If this spell would be put into your graveyard, exile it instead »
class Exileur : public magic::ScriptCarte {
public:
    void resoudre(const magic::Etat&, const magic::ElementPile& element, magic::Effets& fx) override {
        fx.etat.exilerAuLieuDuCimetiere.push_back(element.source);
    }
};

static std::vector<magic::Deck> decksDeCapacites() {
    std::vector<magic::Carte> cartes;
    cartes.push_back(creer("Montagne", "Basic Land — Mountain", "", "({T}: Add {R}.)"));
    cartes.push_back(creer("Montagne", "Basic Land — Mountain", "", "({T}: Add {R}.)"));
    cartes.push_back(creer("Montagne", "Basic Land — Mountain", "", "({T}: Add {R}.)"));
    cartes.push_back(creer("Sentinelle", "Creature — Test", "{R}", "When this creature enters, you get {E}{E}.", "1", "1"));
    cartes.push_back(creer("Martyr", "Creature — Test", "{R}", "When this creature dies, you gain 2 life.", "1", "1"));
    cartes.push_back(creer("Fonceur", "Creature — Test", "{R}", "Whenever this creature attacks, you gain 1 life.", "1", "1"));
    cartes.push_back(creer("Veilleur", "Creature — Test", "{R}", "At the beginning of each upkeep, you gain 1 life.", "1", "1"));
    cartes.push_back(creer("Veilleur", "Creature — Test", "{R}", "At the beginning of each upkeep, you gain 1 life.", "1", "1"));
    cartes.push_back(creer("Optimiste", "Creature — Test", "{R}", "When this creature enters, you may gain 3 life.", "1", "1"));
    cartes.push_back(creer("Mage", "Creature — Test", "{R}", "{T}: Target creature gets +2/+2 until end of turn.", "1", "1"));
    cartes.push_back(creer("Seigneur", "Creature — Test", "{R}", "Other creatures you control get +1/+1.", "2", "2"));
    cartes.push_back(creer("Ours", "Creature — Test", "{R}", "", "2", "2"));
    cartes.push_back(creer("Mystere", "Instant", "{R}", "Exile target nonblue thing."));
    cartes.push_back(creer("Fuite", "Instant", "{R}", "Draw a card. Scry 1."));
    cartes.push_back(creer("Eclair", "Instant", "{R}", "Foudre does something."));
    cartes.push_back(creer("Sacrificeur", "Creature — Test", "{R}", "{T}, Sacrifice a creature: Draw a card.", "1", "1"));
    cartes.push_back(creer("Bibelot", "Artifact", "{1}", "{1}, {T}, Pay {E}: You gain 1 life.\n{T}: Add {C}."));
    for (int i = 0; i < 4; ++i) cartes.push_back(creer("Remplissage", "Instant", "{R}", ""));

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

static magic::ObjetId mettre(magic::Partie& partie, magic::JoueurId joueur, const std::string& nom, magic::Zone zone, int rang = 0) {
    const magic::ObjetId id = trouver(partie, joueur, nom, rang);
    partie.modeBac(true);
    partie.appliquer(joueur, magic::Action::deplacer(id, zone));
    partie.modeBac(false);
    return id;
}

static void produire(magic::Partie& partie, magic::JoueurId joueur, int nombre) {
    for (int i = 0; i < nombre; ++i) {
        const magic::ObjetId terrain = mettre(partie, joueur, "Montagne", magic::Zone::ChampDeBataille, i);
        partie.appliquer(joueur, magic::Action::activerCapaciteMana(terrain));
    }
}

static void passerLesDeux(magic::Partie& partie) {
    partie.appliquer(partie.etat().joueurAttendu, magic::Action::passerPriorite());
    partie.appliquer(partie.etat().joueurAttendu, magic::Action::passerPriorite());
}

static magic::Partie partieEnPrincipale() {
    magic::Partie partie(decksDeCapacites(), 1);
    allerEn(partie, magic::Etape::Principale1);
    return partie;
}

static magic::Lien lien(magic::ObjetId de, magic::Cible vers) {
    magic::Lien l;
    l.de = de;
    l.vers = vers;
    return l;
}

static int forceCourante(const magic::Etat& etat, magic::ObjetId objet) {
    return force_courante(etat, objet);
}

static void testLireLesCapacites() {
    const std::vector<magic::Capacite> sentinelle = magic::lireCapacites(creer("S", "Creature", "{R}", "When this creature enters, you get {E}{E} (two energy counters).\n{T}, Pay {E}: Add one mana of any color."));
    verifier(sentinelle.size() == 2, "une déclenchée et une capacité de mana");
    verifier(sentinelle[0].genre == magic::GenreCapacite::Declenchee && sentinelle[0].declencheur == "entre" && sentinelle[0].effet == "you get {E}{E}.", "déclenchée à l'entrée : " + sentinelle[0].effet);
    verifier(sentinelle[1].genre == magic::GenreCapacite::Mana && sentinelle[1].cout.engager && sentinelle[1].cout.energie == 1, "capacité de mana avec {T} et {E}");

    const std::vector<magic::Capacite> mixte = magic::lireCapacites(creer("M", "Creature", "{R}", "Flying\nWhenever this creature attacks, you may draw a card.\n{2}{R}, {T}: Target creature gets +2/+2 until end of turn.\n+1: You gain 3 life.\n−3: Destroy target creature.\nAt the beginning of your upkeep, scry 1.\nWhen this creature dies, draw a card."));
    verifier(mixte.size() == 6, "six capacités (le mot-clé n'en est pas une)");
    verifier(mixte[0].declencheur == "attaque" && mixte[0].facultative, "attaque, facultative");
    verifier(mixte[1].genre == magic::GenreCapacite::Activee && mixte[1].cout.generique == 2 && mixte[1].cout.engager && mixte[1].supportee, "activée : {2}{R}, {T}");
    verifier(mixte[2].genre == magic::GenreCapacite::Loyaute && mixte[2].loyaute == 1, "loyauté +1");
    verifier(mixte[3].genre == magic::GenreCapacite::Loyaute && mixte[3].loyaute == -3, "loyauté −3");
    verifier(mixte[4].declencheur == "entretien_du_controleur" && mixte[5].declencheur == "meurt", "entretien et mort");

    const std::vector<magic::Capacite> etrange = magic::lireCapacites(creer("E", "Creature", "{R}", "{T}, Sacrifice a creature: Draw a card.\nWhenever a creature enters, gain 1 life."));
    verifier(!etrange[0].supportee && !etrange[1].supportee, "coût de sacrifice et condition inconnue : non supportés");
}

static void testDeclencheurEtEffet() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId sentinelle = mettre(partie, 0, "Sentinelle", magic::Zone::Main);
    produire(partie, 0, 1);
    partie.appliquer(0, magic::Action::lancerSort(sentinelle));
    partie.appliquer(0, magic::Action::passerPriorite());
    magic::Resultat resolution = partie.appliquer(1, magic::Action::passerPriorite());

    verifier(partie.etat().objets[sentinelle].zone == magic::Zone::ChampDeBataille, "la sentinelle est en jeu");
    verifier(partie.etat().pile.size() == 1 && partie.etat().pile[0].genre == magic::GenreElement::CapaciteDeclenchee, "sa capacité est sur la pile");
    verifier(partie.etat().joueurAttendu == 0 && partie.etat().joueurs[0].energie == 0, "Alice a la priorité, pas encore d'énergie");
    bool declencher = false;
    bool empiler = false;
    for (const magic::Evenement& e : resolution.evenements) {
        if (e.regle == "declencher") declencher = true;
        if (e.regle == "empiler_declencheur") empiler = true;
    }
    verifier(declencher && empiler, "événements declencher puis empiler_declencheur");

    magic::Resultat effet = avancerEtape(partie);
    verifier(partie.etat().joueurs[0].energie == 2 && partie.etat().pile.empty(), "la capacité se résout : 2 énergie");

    int gain = -1;
    for (const magic::Evenement& e : partie.journal()) {
        if (e.regle == "gagner_energie") gain = e.id;
    }
    const std::string chaine = magic::Explicateur::explication(partie.journal(), gain);
    verifier(chaine.find("Alice lance Sentinelle. → Sentinelle de Alice se résout. → Alice déplace Sentinelle : pile → champ de bataille. → Sentinelle se déclenche pour Alice. → Sentinelle de Alice se résout. → Alice gagne 2 énergie") == 0,
             "chaîne entrée en jeu → déclencheur → effet : " + chaine);
}

static void testMortEtAttaque() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId martyr = mettre(partie, 0, "Martyr", magic::Zone::ChampDeBataille);
    partie.modeBac(true);
    partie.appliquer(0, magic::Action::deplacer(martyr, magic::Zone::Cimetiere));
    partie.modeBac(false);
    verifier(partie.etat().pile.size() == 1, "« quand ceci meurt » se met sur la pile");
    avancerEtape(partie);
    verifier(partie.etat().joueurs[0].vie == 22, "Alice gagne 2 PV");

    magic::Partie combat(decksDeCapacites(), 1);
    const magic::ObjetId fonceur = mettre(combat, 0, "Fonceur", magic::Zone::ChampDeBataille);
    combat.modeBac(true);
    combat.appliquer(0, magic::Action::finDuTour());
    combat.appliquer(1, magic::Action::finDuTour());
    combat.modeBac(false);
    allerEn(combat, magic::Etape::Attaquants);
    combat.appliquer(0, magic::Action::declarerAttaquants({lien(fonceur, magic::Cible::deJoueur(1))}));
    verifier(combat.etat().pile.size() == 1, "« quand ceci attaque » se met sur la pile");
    combat.appliquer(0, magic::Action::passerPriorite());
    combat.appliquer(1, magic::Action::passerPriorite());
    verifier(combat.etat().joueurs[0].vie == 21 && combat.etat().etape == magic::Etape::Attaquants, "Alice gagne 1 PV, toujours à l'étape des attaquants");
}

static void testOrdreAPNAP() {
    magic::Partie partie(decksDeCapacites(), 1);
    const magic::ObjetId a1 = mettre(partie, 0, "Veilleur", magic::Zone::ChampDeBataille, 0);
    const magic::ObjetId a2 = mettre(partie, 0, "Veilleur", magic::Zone::ChampDeBataille, 1);
    const magic::ObjetId b1 = mettre(partie, 1, "Veilleur", magic::Zone::ChampDeBataille, 0);
    partie.modeBac(true);
    partie.appliquer(0, magic::Action::finDuTour());
    partie.modeBac(false);

    verifier(partie.etat().tour == 2 && partie.etat().joueurActif == 1 && partie.etat().etape == magic::Etape::Entretien, "entretien de Bob");
    verifier(partie.etat().pile.size() == 1 && partie.etat().pile[0].source == b1, "le déclencheur du joueur actif (Bob) est empilé en premier");
    verifier(partie.etat().declencheursEnAttente.size() == 2, "ceux d'Alice attendent");
    verifier(partie.etat().choix.actif && partie.etat().choix.genre == magic::GenreChoix::Ordre && partie.etat().choix.joueur == 0, "Alice ordonne ses deux déclencheurs");
    verifier(partie.etat().choix.options.size() == 2 && partie.etat().choix.min == 2 && partie.etat().joueurAttendu == 0, "deux déclencheurs à ordonner");

    magic::Resultat ordre = partie.appliquer(0, magic::Action::choisir({1, 0}));
    verifier(ordre.accepte && !partie.etat().choix.actif && partie.etat().declencheursEnAttente.empty(), "tous sont sur la pile");
    verifier(partie.etat().pile.size() == 3, "trois éléments sur la pile");
    verifier(partie.etat().pile[0].source == b1 && partie.etat().pile[1].source == a2 && partie.etat().pile[2].source == a1,
             "Bob au fond, puis ceux d'Alice dans l'ordre choisi");

    passerLesDeux(partie);
    verifier(partie.etat().joueurs[0].vie == 21 && partie.etat().joueurs[1].vie == 20, "le dernier empilé se résout le premier");
    passerLesDeux(partie);
    passerLesDeux(partie);
    verifier(partie.etat().joueurs[0].vie == 22 && partie.etat().joueurs[1].vie == 21 && partie.etat().pile.empty(), "puis les autres");
}

static void testChoixPeut() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId optimiste = mettre(partie, 0, "Optimiste", magic::Zone::Main);
    produire(partie, 0, 1);
    partie.appliquer(0, magic::Action::lancerSort(optimiste));
    passerLesDeux(partie);
    passerLesDeux(partie);
    verifier(partie.etat().choix.actif && partie.etat().choix.genre == magic::GenreChoix::OuiNon && partie.etat().choix.joueur == 0, "« you may » : Alice doit répondre");
    verifier(partie.appliquer(0, magic::Action::choisir({2})).regle == "choix_hors_options", "oui ou non seulement");
    partie.appliquer(0, magic::Action::choisir({1}));
    verifier(partie.etat().joueurs[0].vie == 23, "oui : +3 PV");

    magic::Partie non = partieEnPrincipale();
    const magic::ObjetId autre = mettre(non, 0, "Optimiste", magic::Zone::Main);
    produire(non, 0, 1);
    non.appliquer(0, magic::Action::lancerSort(autre));
    passerLesDeux(non);
    passerLesDeux(non);
    non.appliquer(0, magic::Action::choisir({0}));
    verifier(non.etat().joueurs[0].vie == 20 && !non.etat().choix.actif, "non : rien ne se passe");
}

static void testEffetNonImplemente() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId mystere = mettre(partie, 0, "Mystere", magic::Zone::Main);
    produire(partie, 0, 1);
    partie.appliquer(0, magic::Action::lancerSort(mystere));
    partie.appliquer(0, magic::Action::passerPriorite());
    magic::Resultat resolution = partie.appliquer(1, magic::Action::passerPriorite());

    verifier(partie.etat().objets[mystere].zone == magic::Zone::Cimetiere, "le sort est tout de même résolu");
    bool trouve = false;
    for (const magic::Evenement& e : resolution.evenements) {
        if (e.regle == "effet_non_implemente") {
            trouve = true;
            verifier(e.texte == "L'effet de Mystere n'est pas encore implémenté : il se résout sans rien faire.", "texte : " + e.texte);
        }
    }
    verifier(trouve, "l'effet manquant est signalé, jamais en silence");
}

static void testEffetsSimples() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId fuite = mettre(partie, 0, "Fuite", magic::Zone::Main);
    produire(partie, 0, 1);
    const size_t avant = partie.etat().joueurs[0].zone(magic::Zone::Main).size();
    partie.appliquer(0, magic::Action::lancerSort(fuite));
    passerLesDeux(partie);
    verifier(partie.etat().joueurs[0].zone(magic::Zone::Main).size() == avant, "« Draw a card » : Alice lance le sort (-1) et pioche (+1)");
    verifier(partie.etat().choix.actif && partie.etat().choix.genre == magic::GenreChoix::Surveillance, "« Scry 1 » : choix de surveillance");
}

static void testCapaciteActivee() {
    magic::Registre::vider();
    magic::Registre::enregistrer("Mage", std::make_shared<Gonfleur>());
    magic::Partie partie(decksDeCapacites(), 1);
    const magic::ObjetId mage = mettre(partie, 0, "Mage", magic::Zone::ChampDeBataille);
    const magic::ObjetId ours = mettre(partie, 0, "Ours", magic::Zone::ChampDeBataille);
    allerEn(partie, magic::Etape::Principale1);

    magic::Action activation = magic::Action::activerCapacite(mage, 0);
    activation.cibles = {magic::Cible::deObjet(ours)};
    verifier(partie.appliquer(0, activation).regle == "capacite_mal_d_invocation", "pas de {T} le tour où la créature arrive");

    partie.modeBac(true);
    partie.appliquer(0, magic::Action::finDuTour());
    partie.appliquer(1, magic::Action::finDuTour());
    partie.modeBac(false);
    allerEn(partie, magic::Etape::Principale1);

    verifier(partie.appliquer(0, magic::Action::activerCapacite(mage, 0)).regle == "nombre_de_cibles", "une cible est demandée");
    verifier(partie.appliquer(0, magic::Action::activerCapacite(mage, 5)).regle == "capacite_inconnue", "capacité inconnue");
    verifier(partie.appliquer(1, magic::Action::activerCapacite(mage, 0)).regle == "pas_la_priorite", "Bob n'a pas la priorité");

    magic::Resultat resultat = partie.appliquer(0, activation);
    verifier(resultat.accepte, "capacité activée");
    verifier(resultat.evenements[0].regle == "activer_capacite" && resultat.evenements[1].regle == "engager" && resultat.evenements.back().regle == "empiler_capacite", "activer, engager, empiler");
    verifier(partie.etat().objets[mage].engage && partie.etat().pile.size() == 1 && partie.etat().pile[0].genre == magic::GenreElement::CapaciteActivee, "le mage est engagé, la capacité est sur la pile");
    verifier(partie.appliquer(0, activation).regle == "capacite_engagee", "pas deux fois");

    verifier(forceCourante(partie.etat(), ours) == 2, "avant la résolution : 2");
    passerLesDeux(partie);
    verifier(forceCourante(partie.etat(), ours) == 4, "après la résolution : 4");
    verifier(partie.etat().effets.size() == 1, "un effet continu");

    allerEn(partie, magic::Etape::Fin);
    magic::Resultat fin = avancerEtape(partie);
    verifier(partie.etat().effets.empty() && forceCourante(partie.etat(), ours) == 2, "l'effet « jusqu'à la fin du tour » disparaît au nettoyage");
    bool retire = false;
    for (const magic::Evenement& e : fin.evenements) {
        if (e.regle == "fin_des_effets" && e.parametres.at("nombre") == 1) retire = true;
    }
    verifier(retire, "événement fin_des_effets");
    magic::Registre::vider();
}

static void testEffetStatique() {
    magic::Registre::vider();
    magic::Registre::enregistrer("Seigneur", std::make_shared<Seigneur>());
    magic::Partie partie(decksDeCapacites(), 1);
    const magic::ObjetId ours = mettre(partie, 0, "Ours", magic::Zone::ChampDeBataille);
    const magic::ObjetId ourBob = mettre(partie, 1, "Ours", magic::Zone::ChampDeBataille);
    const magic::ObjetId seigneur = mettre(partie, 0, "Seigneur", magic::Zone::ChampDeBataille);

    verifier(forceCourante(partie.etat(), ours) == 3, "l'ours d'Alice gagne +1/+1");
    verifier(forceCourante(partie.etat(), seigneur) == 2, "le seigneur ne se bonifie pas lui-même");
    verifier(forceCourante(partie.etat(), ourBob) == 2, "l'ours de Bob n'est pas touché");

    partie.modeBac(true);
    partie.appliquer(0, magic::Action::deplacer(seigneur, magic::Zone::Cimetiere));
    partie.modeBac(false);
    verifier(forceCourante(partie.etat(), ours) == 2 && partie.etat().effets.empty(), "sans le seigneur, l'effet disparaît");
    magic::Registre::vider();
}

static void testRemplacement() {
    magic::Registre::vider();
    magic::Registre::enregistrer("Eclair", std::make_shared<Exileur>());
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId eclair = mettre(partie, 0, "Eclair", magic::Zone::Main);
    produire(partie, 0, 1);
    partie.appliquer(0, magic::Action::lancerSort(eclair));
    partie.appliquer(0, magic::Action::passerPriorite());
    magic::Resultat resolution = partie.appliquer(1, magic::Action::passerPriorite());

    verifier(partie.etat().objets[eclair].zone == magic::Zone::Exil, "le sort va en exil au lieu du cimetière");
    bool remplacement = false;
    for (const magic::Evenement& e : resolution.evenements) {
        if (e.regle == "remplacement" && e.texte == "Eclair va en exil au lieu d'aller en cimetière.") remplacement = true;
    }
    verifier(remplacement, "événement de remplacement");
    verifier(partie.etat().exilerAuLieuDuCimetiere.empty(), "le remplacement est consommé");
    magic::Registre::vider();
}

static void testCapacitesRefusees() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId sacrificeur = mettre(partie, 0, "Sacrificeur", magic::Zone::ChampDeBataille);
    const magic::ObjetId bibelot = mettre(partie, 0, "Bibelot", magic::Zone::ChampDeBataille);
    verifier(partie.appliquer(0, magic::Action::activerCapacite(sacrificeur, 0)).regle == "capacite_non_supportee", "le sacrifice n'est pas géré");
    verifier(partie.appliquer(0, magic::Action::activerCapacite(bibelot, 1)).regle == "capacite_inconnue", "une capacité de mana s'active par ActiverCapaciteMana");
    magic::Resultat energie = partie.appliquer(0, magic::Action::activerCapacite(bibelot, 0));
    verifier(energie.regle == "energie_insuffisante" && energie.parametres.at("manque") == 1, "il manque 1 énergie");
    verifier(partie.appliquer(1, magic::Action::activerCapacite(bibelot, 0)).regle == "pas_la_priorite", "pas la priorité");
}

int main() {
    testLireLesCapacites();
    testDeclencheurEtEffet();
    testMortEtAttaque();
    testOrdreAPNAP();
    testChoixPeut();
    testEffetNonImplemente();
    testEffetsSimples();
    testCapaciteActivee();
    testEffetStatique();
    testRemplacement();
    testCapacitesRefusees();
    return resumer();
}
