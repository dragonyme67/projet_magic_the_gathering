#include "Test.hpp"

#include "Tools.hpp"
#include "magic/Capacite.hpp"
#include "magic/Script.hpp"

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

// pose 2 compteurs +1/+1 puis un -1/-1 sur la première cible
class Fluctuant : public magic::ScriptCarte {
public:
    void resoudre(const magic::Etat&, const magic::ElementPile& element, magic::Effets& fx) override {
        fx.poserCompteur(element.cibles[0].id, "+1/+1", 2, element.source);
        fx.poserCompteur(element.cibles[0].id, "-1/-1", 1, element.source);
    }
};

static std::vector<magic::Deck> decksKaladesh() {
    std::vector<magic::Carte> cartes;
    for (int i = 0; i < 6; ++i) cartes.push_back(creer("Montagne", "Basic Land — Mountain", "", "({T}: Add {R}.)"));
    cartes.push_back(creer("Centre", "Land", "", "When this land enters, you get {E}.\n{T}: Add {C}.\n{T}, Pay {E}: Add one mana of any color."));
    cartes.push_back(creer("Ours", "Creature — Bear", "{R}", "", "2", "2"));
    cartes.push_back(creer("Loup", "Creature — Wolf", "{R}", "", "2", "2"));
    cartes.push_back(creer("Camion", "Artifact — Vehicle", "{R}", "Crew 2 (Tap any number of creatures you control with total power 2 or more: This Vehicle becomes an artifact creature until end of turn.)", "4", "3"));
    cartes.push_back(creer("Fabricant", "Creature — Test", "{R}", "Fabricate 2 (When this creature enters, put two +1/+1 counters on it or create two 1/1 colorless Servo artifact creature tokens.)", "1", "1"));
    magic::Carte garde = creer("Garde", "Legendary Planeswalker — Test", "{R}", "+1: You gain 3 life.\n−3: Destroy target creature.");
    garde.loyaute = "4";
    cartes.push_back(garde);
    cartes.push_back(creer("Force", "Enchantment — Aura", "{R}", "Enchant creature\nEnchanted creature gets +2/+2 and has flying."));
    cartes.push_back(creer("Epee", "Artifact — Equipment", "{R}", "Equipped creature gets +1/+1.\nEquip {1}"));
    cartes.push_back(creer("Fluctuant", "Instant", "{R}", "Put two +1/+1 counters and one -1/-1 counter on target creature."));
    cartes.push_back(creer("Mage", "Creature — Test", "{R}", "{2}, Pay {E}{E}: You gain 5 life.", "1", "1"));
    cartes.push_back(creer("Remplissage", "Instant", "{R}", ""));
    for (int i = 0; i < 20; ++i) cartes.push_back(creer("Remplissage", "Instant", "{R}", ""));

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
    magic::Partie partie(decksKaladesh(), 1);
    allerEn(partie, magic::Etape::Principale1);
    return partie;
}

// deux tours plus tard : les permanents mis en jeu avant ne sont plus « malades »
static void tourDAlice(magic::Partie& partie) {
    partie.modeBac(true);
    partie.appliquer(0, magic::Action::finDuTour());
    partie.appliquer(1, magic::Action::finDuTour());
    partie.modeBac(false);
}

static magic::Lien lien(magic::ObjetId de, magic::Cible vers) {
    magic::Lien l;
    l.de = de;
    l.vers = vers;
    return l;
}

static magic::Action avec(magic::Action action, const std::vector<magic::Cible>& cibles) {
    action.cibles = cibles;
    return action;
}

static void testEnergie() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId mage = mettre(partie, 0, "Mage", magic::Zone::ChampDeBataille);
    mettre(partie, 0, "Montagne", magic::Zone::ChampDeBataille, 0);
    mettre(partie, 0, "Montagne", magic::Zone::ChampDeBataille, 1);
    produire(partie, 0, 2);
    magic::Resultat sans = partie.appliquer(0, magic::Action::activerCapacite(mage, 0));
    verifier(sans.regle == "energie_insuffisante" && sans.parametres.at("manque") == 2 && sans.refus == "Il vous manque 2 énergie.", "payer 2 énergie sans en avoir : refusé (manque 2)");

    partie.modeBac(true);
    const magic::ObjetId centre = trouver(partie, 0, "Centre");
    partie.appliquer(0, magic::Action::deplacer(centre, magic::Zone::ChampDeBataille));
    partie.modeBac(false);
    verifier(partie.etat().joueurs[0].energie == 0, "pas d'énergie sans le déclencheur");
    passerLesDeux(partie);
    verifier(partie.etat().joueurs[0].energie == 1, "le centre donne 1 énergie");

    magic::Resultat unPeu = partie.appliquer(0, magic::Action::activerCapacite(mage, 0));
    verifier(unPeu.regle == "energie_insuffisante" && unPeu.parametres.at("manque") == 1, "avec 1 énergie : il en manque encore 1");

    verifier(partie.appliquer(0, magic::Action::activerCapaciteMana(centre, magic::Mana::Nombre, 1)).regle == "mana_a_choisir", "« n'importe quelle couleur » : la couleur est à choisir");
    magic::Resultat couleur = partie.appliquer(0, magic::Action::activerCapaciteMana(centre, magic::Mana::Rouge, 1));
    verifier(couleur.accepte && couleur.evenements[1].regle == "payer_energie" && couleur.evenements[2].regle == "produire_mana", "engager, payer l'énergie, produire du mana");
    verifier(partie.etat().joueurs[0].energie == 0 && partie.etat().joueurs[0].reserve[static_cast<int>(magic::Mana::Rouge)] == 3, "0 énergie, un mana rouge de plus (3 au total)");
    verifier(partie.appliquer(0, magic::Action::activerCapaciteMana(centre, magic::Mana::Rouge, 0)).regle == "mana_deja_engage", "le centre est déjà engagé");
}

static void testVehicule() {
    magic::Partie partie(decksKaladesh(), 1);
    const magic::ObjetId camion = mettre(partie, 0, "Camion", magic::Zone::ChampDeBataille);
    const magic::ObjetId ours = mettre(partie, 0, "Ours", magic::Zone::ChampDeBataille);
    const magic::ObjetId loup = mettre(partie, 0, "Loup", magic::Zone::ChampDeBataille);
    tourDAlice(partie);
    allerEn(partie, magic::Etape::Principale1);

    verifier(!a_le_type(partie.etat(), camion, "Creature"), "le véhicule n'est pas une créature");
    magic::Resultat faible = partie.appliquer(0, magic::Action::piloter(camion, {}));
    verifier(faible.regle == "equipage_insuffisant" && faible.parametres.at("manque") == 2, "équipage vide : il manque 2 de force");
    verifier(partie.appliquer(0, magic::Action::piloter(ours, {loup})).regle == "equipage_pas_vehicule", "l'ours n'est pas un véhicule");
    verifier(partie.appliquer(0, magic::Action::piloter(camion, {camion})).regle == "equipage_pas_creature", "le véhicule n'est pas une créature");
    verifier(partie.appliquer(0, magic::Action::piloter(camion, {ours, ours})).regle == "equipage_double", "pas deux fois la même créature");
    verifier(partie.appliquer(1, magic::Action::piloter(camion, {ours})).regle == "pas_la_priorite", "Bob n'a pas la priorité");

    magic::Resultat pilotage = partie.appliquer(0, magic::Action::piloter(camion, {ours}));
    verifier(pilotage.accepte && pilotage.evenements[0].regle == "piloter" && pilotage.evenements[1].regle == "engager", "piloter, puis l'engagement de l'équipage");
    verifier(partie.etat().objets[ours].engage && partie.etat().pile.size() == 1, "l'ours est engagé, le pilotage est sur la pile");
    verifier(!a_le_type(partie.etat(), camion, "Creature"), "pas encore une créature");
    passerLesDeux(partie);
    verifier(a_le_type(partie.etat(), camion, "Creature") && force_courante(partie.etat(), camion) == 4, "le véhicule est une créature 4/3");

    allerEn(partie, magic::Etape::Attaquants);
    verifier(partie.appliquer(0, magic::Action::declarerAttaquants({lien(ours, magic::Cible::deJoueur(1))})).regle == "attaquant_engage", "l'ours engagé ne peut pas attaquer");
    magic::Resultat attaque = partie.appliquer(0, magic::Action::declarerAttaquants({lien(camion, magic::Cible::deJoueur(1)), lien(loup, magic::Cible::deJoueur(1))}));
    verifier(attaque.accepte, "le véhicule piloté attaque avec le loup");
    passerLesDeux(partie);
    passerLesDeux(partie);
    verifier(partie.etat().joueurs[1].vie == 14, "4 + 2 dégâts");

    allerEn(partie, magic::Etape::Fin);
    avancerEtape(partie);
    verifier(!a_le_type(partie.etat(), camion, "Creature") && partie.etat().effets.empty(), "au nettoyage, le véhicule cesse d'être une créature");
}

static void testVehiculeMalade() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId camion = mettre(partie, 0, "Camion", magic::Zone::ChampDeBataille);
    const magic::ObjetId ours = mettre(partie, 0, "Ours", magic::Zone::ChampDeBataille);
    verifier(partie.appliquer(0, magic::Action::piloter(camion, {ours})).accepte, "une créature « malade » peut piloter");
    passerLesDeux(partie);
    allerEn(partie, magic::Etape::FinCombat);
    verifier(partie.etat().etape == magic::Etape::FinCombat, "le véhicule arrivé ce tour-ci ne peut pas attaquer : étape des attaquants sautée");
}

static void testFabrication() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId fabricant = mettre(partie, 0, "Fabricant", magic::Zone::Main);
    produire(partie, 0, 1);
    partie.appliquer(0, magic::Action::lancerSort(fabricant));
    passerLesDeux(partie);
    passerLesDeux(partie);
    verifier(partie.etat().choix.actif && partie.etat().choix.genre == magic::GenreChoix::Mode && partie.etat().choix.joueur == 0, "Alice choisit : compteurs ou Servos");

    magic::Resultat compteurs = partie.appliquer(0, magic::Action::choisir({0}));
    verifier(compteurs.accepte && partie.etat().objets[fabricant].compteurs.at("+1/+1") == 2, "deux compteurs +1/+1");
    verifier(force_courante(partie.etat(), fabricant) == 3 && endurance_courante(partie.etat(), fabricant) == 3, "le fabricant est un 3/3");
    verifier(compteurs.evenements.back().regle == "poser_compteur", "événement poser_compteur");

    magic::Partie autre = partieEnPrincipale();
    const magic::ObjetId f2 = mettre(autre, 0, "Fabricant", magic::Zone::Main);
    produire(autre, 0, 1);
    autre.appliquer(0, magic::Action::lancerSort(f2));
    passerLesDeux(autre);
    passerLesDeux(autre);
    magic::Resultat servos = autre.appliquer(0, magic::Action::choisir({1}));
    int jetons = 0;
    magic::ObjetId premierJeton = magic::kAucunObjet;
    for (const magic::Objet& objet : autre.etat().objets) {
        if (objet.jeton && objet.zone == magic::Zone::ChampDeBataille) {
            ++jetons;
            premierJeton = objet.id;
        }
    }
    verifier(jetons == 2 && force_courante(autre.etat(), f2) == 1, "deux Servos 1/1, le fabricant reste 1/1");
    verifier(servos.evenements.back().regle == "creer_jeton" && servos.evenements.back().texte == "Alice crée un jeton Servo.", "phrase : " + servos.evenements.back().texte);
    verifier(a_le_type(autre.etat(), premierJeton, "Artifact") && a_le_type(autre.etat(), premierJeton, "Creature"), "un Servo est une créature artefact");

    autre.modeBac(true);
    autre.appliquer(0, magic::Action::deplacer(premierJeton, magic::Zone::Cimetiere));
    autre.modeBac(false);
    verifier(autre.etat().objets[premierJeton].zone == magic::Zone::Disparu, "un jeton hors du champ de bataille cesse d'exister");
    verifier(autre.journal().back().regle == "jeton_disparait", "événement jeton_disparait");
}

static void testPlaneswalker() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId garde = mettre(partie, 0, "Garde", magic::Zone::Main);
    const magic::ObjetId loup = mettre(partie, 1, "Loup", magic::Zone::ChampDeBataille);
    produire(partie, 0, 1);
    partie.appliquer(0, magic::Action::lancerSort(garde));
    verifier(partie.appliquer(0, magic::Action::activerCapacite(garde, 0)).regle == "capacite_pas_en_jeu", "pas avant d'être en jeu");
    passerLesDeux(partie);
    verifier(partie.etat().objets[garde].zone == magic::Zone::ChampDeBataille && nb_compteurs(partie.etat(), garde, "loyaute") == 4, "il arrive avec 4 de loyauté");
    verifier(partie.journal().back().regle == "changer_loyaute", "événement changer_loyaute");

    verifier(partie.appliquer(0, magic::Action::activerCapacite(garde, 1)).regle == "nombre_de_cibles", "−3 demande une cible");
    magic::Resultat plus = partie.appliquer(0, magic::Action::activerCapacite(garde, 0));
    verifier(plus.accepte && nb_compteurs(partie.etat(), garde, "loyaute") == 5, "+1 : loyauté 5");
    verifier(partie.appliquer(0, avec(magic::Action::activerCapacite(garde, 1), {magic::Cible::deObjet(loup)})).regle == "loyaute_deja_activee", "une seule capacité par tour");
    verifier(partie.appliquer(0, magic::Action::activerCapacite(garde, 0)).regle == "loyaute_deja_activee", "pas deux fois la même non plus");

    passerLesDeux(partie);
    verifier(partie.etat().joueurs[0].vie == 23, "la capacité résolue : +3 PV");
}

static void testPlaneswalkerAttaque() {
    magic::Partie partie(decksKaladesh(), 1);
    const magic::ObjetId garde = mettre(partie, 0, "Garde", magic::Zone::ChampDeBataille);
    const magic::ObjetId loup = mettre(partie, 1, "Loup", magic::Zone::ChampDeBataille);
    verifier(nb_compteurs(partie.etat(), garde, "loyaute") == 4, "loyauté à l'arrivée");
    partie.modeBac(true);
    partie.appliquer(0, magic::Action::finDuTour());
    partie.modeBac(false);
    allerEn(partie, magic::Etape::Attaquants);
    verifier(partie.appliquer(1, magic::Action::declarerAttaquants({lien(loup, magic::Cible::deObjet(loup))})).regle == "cible_attaque_invalide", "on n'attaque pas une créature");
    partie.appliquer(1, magic::Action::declarerAttaquants({lien(loup, magic::Cible::deObjet(garde))}));
    passerLesDeux(partie);
    passerLesDeux(partie);
    verifier(nb_compteurs(partie.etat(), garde, "loyaute") == 2, "2 dégâts : 2 compteurs de loyauté en moins");
}

static void testPlaneswalkerMeurt() {
    magic::Partie partie(decksKaladesh(), 1);
    const magic::ObjetId garde = mettre(partie, 0, "Garde", magic::Zone::ChampDeBataille);
    const magic::ObjetId ours = mettre(partie, 1, "Ours", magic::Zone::ChampDeBataille);
    const magic::ObjetId loup = mettre(partie, 1, "Loup", magic::Zone::ChampDeBataille);
    partie.modeBac(true);
    partie.appliquer(0, magic::Action::finDuTour());
    partie.modeBac(false);
    allerEn(partie, magic::Etape::Attaquants);
    partie.appliquer(1, magic::Action::declarerAttaquants({lien(ours, magic::Cible::deObjet(garde)), lien(loup, magic::Cible::deObjet(garde))}));
    passerLesDeux(partie);
    passerLesDeux(partie);
    verifier(partie.etat().objets[garde].zone == magic::Zone::Cimetiere, "4 dégâts : le planeswalker meurt");
    bool regle = false;
    for (const magic::Evenement& e : partie.journal()) {
        if (e.regle == "mort_loyaute_nulle") regle = true;
    }
    verifier(regle, "événement mort_loyaute_nulle");
}

static void testAura() {
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId ours = mettre(partie, 0, "Ours", magic::Zone::ChampDeBataille);
    const magic::ObjetId force = mettre(partie, 0, "Force", magic::Zone::Main);
    produire(partie, 0, 1);
    partie.appliquer(0, avec(magic::Action::lancerSort(force), {magic::Cible::deObjet(ours)}));
    passerLesDeux(partie);

    verifier(partie.etat().objets[force].zone == magic::Zone::ChampDeBataille && partie.etat().objets[force].attacheA == ours, "l'aura arrive attachée à l'ours");
    verifier(force_courante(partie.etat(), ours) == 4 && endurance_courante(partie.etat(), ours) == 4, "l'ours est un 4/4");
    verifier(a_un_mot_cle(partie.etat(), ours, "Flying"), "l'ours a le vol");

    partie.modeBac(true);
    partie.appliquer(0, magic::Action::deplacer(ours, magic::Zone::Cimetiere));
    partie.modeBac(false);
    verifier(partie.etat().objets[force].zone == magic::Zone::Cimetiere, "sans sa cible, l'aura va au cimetière");
    verifier(partie.journal().back().regle == "aura_orpheline" || partie.journal()[partie.journal().size() - 1].source == "arbitre", "règle de l'aura orpheline");
}

static void testEquipement() {
    magic::Partie partie(decksKaladesh(), 1);
    const magic::ObjetId epee = mettre(partie, 0, "Epee", magic::Zone::ChampDeBataille);
    const magic::ObjetId ours = mettre(partie, 0, "Ours", magic::Zone::ChampDeBataille);
    const magic::ObjetId loup = mettre(partie, 0, "Loup", magic::Zone::ChampDeBataille);
    allerEn(partie, magic::Etape::Principale1);
    const std::vector<magic::Capacite> capacites = magic::lireCapacites(*partie.etat().objets[epee].carte);
    verifier(capacites.size() == 1 && capacites[0].rituel && capacites[0].cout.generique == 1, "Equip {1} est une capacité activée à vitesse de rituel");

    verifier(partie.appliquer(0, avec(magic::Action::activerCapacite(epee, 0), {magic::Cible::deObjet(ours)})).regle == "mana_insuffisant", "il faut {1}");
    produire(partie, 0, 2);
    verifier(partie.appliquer(0, avec(magic::Action::activerCapacite(epee, 0), {magic::Cible::deJoueur(1)})).regle == "cible_illegale", "pas un joueur");
    magic::Resultat equiper = partie.appliquer(0, avec(magic::Action::activerCapacite(epee, 0), {magic::Cible::deObjet(ours)}));
    verifier(equiper.accepte, "équiper l'ours");
    verifier(force_courante(partie.etat(), ours) == 2, "pas encore équipé");
    passerLesDeux(partie);
    verifier(partie.etat().objets[epee].attacheA == ours && force_courante(partie.etat(), ours) == 3, "l'ours est équipé : 3/3");
    verifier(partie.journal().back().regle == "attacher", "événement attacher");

    partie.appliquer(0, avec(magic::Action::activerCapacite(epee, 0), {magic::Cible::deObjet(loup)}));
    passerLesDeux(partie);
    verifier(force_courante(partie.etat(), ours) == 2 && force_courante(partie.etat(), loup) == 3, "l'équipement change de créature");

    allerEn(partie, magic::Etape::DebutCombat);
    verifier(partie.appliquer(0, avec(magic::Action::activerCapacite(epee, 0), {magic::Cible::deObjet(ours)})).regle == "capacite_timing", "équiper est une capacité de rituel : pas en combat");
    partie.modeBac(true);
    partie.appliquer(0, magic::Action::deplacer(loup, magic::Zone::Cimetiere));
    partie.modeBac(false);
    verifier(partie.etat().objets[epee].attacheA == magic::kAucunObjet && partie.etat().objets[epee].zone == magic::Zone::ChampDeBataille, "l'équipement reste, détaché");
    verifier(partie.journal().back().regle == "detacher", "événement detacher");
}

static void testCompteursQuiSAnnulent() {
    magic::Registre::vider();
    magic::Registre::enregistrer("Fluctuant", std::make_shared<Fluctuant>());
    magic::Partie partie = partieEnPrincipale();
    const magic::ObjetId ours = mettre(partie, 0, "Ours", magic::Zone::ChampDeBataille);
    const magic::ObjetId fluctuant = mettre(partie, 0, "Fluctuant", magic::Zone::Main);
    produire(partie, 0, 1);
    partie.appliquer(0, avec(magic::Action::lancerSort(fluctuant), {magic::Cible::deObjet(ours)}));
    passerLesDeux(partie);
    verifier(nb_compteurs(partie.etat(), ours, "+1/+1") == 1 && nb_compteurs(partie.etat(), ours, "-1/-1") == 0, "un +1/+1 et un -1/-1 s'annulent : il reste un +1/+1");
    verifier(force_courante(partie.etat(), ours) == 3, "l'ours est un 3/3");
    magic::Registre::vider();
}

int main() {
    testEnergie();
    testVehicule();
    testVehiculeMalade();
    testFabrication();
    testPlaneswalker();
    testPlaneswalkerAttaque();
    testPlaneswalkerMeurt();
    testAura();
    testEquipement();
    testCompteursQuiSAnnulent();
    return resumer();
}
