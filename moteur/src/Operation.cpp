#include "magic/Operation.hpp"

#include "magic/Capacite.hpp"
#include "magic/Explicateur.hpp"
#include "magic/Jetons.hpp"

namespace magic {

Operation::Operation(Etat& e, Journal& j, Arbitre* a) : etat(e), journal(j), arbitre(a) {}

static const char* const kRegles[] = {
    "mise_en_place", "premier_joueur", "mulligan", "garder_main", "choix_fond", "piocher", "deplacer", "jouer_terrain", "engager", "degager", "produire_mana", "annuler_mana",
    "changer_vie", "vider_reserve", "degagement", "passer_priorite", "empiler", "cibler_objet", "cibler_joueur", "choix_defausse", "choix_surveillance", "choix_oui_non", "choix_mode", "choix_ordre", "choix_fait", "surveillance_fond", "au_cimetiere", "declarer_attaquants", "attaquant_vers_joueur", "attaquant_vers_objet", "aucune_attaque", "declarer_bloqueurs", "bloquer", "aucun_blocage", "repartir_degats", "degats_joueur", "degats_objet", "retirer_degats", "pioche_vide", "abandon", "choix_legende", "gagner_energie", "declencher", "empiler_declencheur", "activer_capacite", "empiler_capacite", "effet_continu", "fin_des_effets", "effet_non_implemente", "remplacement", "poser_compteur", "changer_loyaute", "creer_jeton", "attacher", "detacher", "piloter", "effet_type", "effet_mot_cle", "lancer_sort", "payer_mana", "payer_energie", "resolution", "fin_d_etape", "debut_etape", "pioche_sautee", "defausser", "fin_du_tour", "choix_cible",
};

std::vector<std::string> Operation::regles() {
    std::vector<std::string> noms;
    for (const char* nom : kRegles) noms.push_back(nom);
    return noms;
}

int Operation::noter(const std::string& type, const std::string& regle, const std::map<std::string, int>& parametres, const std::string& source) {
    Evenement evenement;
    evenement.cause = cause;
    evenement.source = source;
    evenement.type = type;
    evenement.regle = regle;
    evenement.parametres = parametres;
    evenement.cr = Explicateur::cr(regle);
    evenement.texte = Explicateur::phrase(etat, evenement);
    return journal.noter(evenement);
}

int Operation::noter(const std::string& regle, const std::map<std::string, int>& parametres) {
    return noter(regle, regle, parametres, auteur);
}

ObjetId Operation::piocher(JoueurId joueur) {
    const ObjetId objet = etat.piocher(joueur);
    if (objet == kAucunObjet) {
        etat.joueurs[joueur].aPiocheAVide = true;
        noter("pioche_vide", {{"joueur", joueur}});
        return kAucunObjet;
    }

    noter("piocher", {{"joueur", joueur}, {"objet", objet}});
    return objet;
}

int Operation::deplacer(JoueurId joueur, ObjetId objet, Zone destination, const std::string& regle) {
    const Zone origine = etat.objets[objet].zone;
    if (arbitre != nullptr) {
        const Zone voulue = arbitre->remplacerZone(etat, objet, origine, destination);
        if (voulue != destination) {
            noter("remplacement", "remplacement", {{"objet", objet}, {"prevu", static_cast<int>(destination)}, {"arrivee", static_cast<int>(voulue)}}, auteur);
            std::vector<ObjetId> restants;
            for (ObjetId o : etat.exilerAuLieuDuCimetiere) {
                if (o != objet) restants.push_back(o);
            }
            etat.exilerAuLieuDuCimetiere = restants;
            destination = voulue;
        }
    }
    etat.deplacer(objet, destination);
    return noter("deplacer", regle, {{"joueur", joueur}, {"objet", objet}, {"origine", static_cast<int>(origine)}, {"arrivee", static_cast<int>(destination)}}, auteur);
}

int Operation::jouerTerrain(JoueurId joueur, ObjetId objet) {
    etat.deplacer(objet, Zone::ChampDeBataille);
    ++etat.joueurs[joueur].terrainsJoues;
    return noter("jouer_terrain", {{"joueur", joueur}, {"objet", objet}});
}

int Operation::engager(JoueurId joueur, ObjetId objet, bool engage) {
    etat.engager(objet, engage);
    return noter(engage ? "engager" : "degager", {{"joueur", joueur}, {"objet", objet}, {"engage", engage ? 1 : 0}});
}

int Operation::produireMana(JoueurId joueur, ObjetId source, Mana mana) {
    etat.ajouterMana(joueur, mana, 1);
    return noter("produire_mana", {{"joueur", joueur}, {"objet", source}, {"mana", static_cast<int>(mana)}});
}

int Operation::annulerMana(JoueurId joueur, ObjetId source, Mana mana, int energie) {
    etat.ajouterMana(joueur, mana, -1);
    if (energie > 0) etat.joueurs.at(joueur).energie += energie;
    return noter("annuler_mana", {{"joueur", joueur}, {"objet", source}, {"mana", static_cast<int>(mana)}});
}

int Operation::changerVie(JoueurId cible, int delta, const std::string& regle, ObjetId source) {
    etat.changerVie(cible, delta);
    std::map<std::string, int> parametres = {{"cible", cible}, {"variation", delta}, {"vie", etat.joueurs[cible].vie}};
    if (source != kAucunObjet) parametres["objet"] = source;
    return noter("changer_vie", regle, parametres, auteur);
}

int Operation::infligerDegats(ObjetId source, const Cible& cible, int montant, bool combat) {
    if (cible.joueur) {
        etat.changerVie(cible.id, -montant);
        return noter("degats", "degats_joueur", {{"objet", source}, {"cible", cible.id}, {"montant", montant}, {"combat", combat ? 1 : 0}, {"vie", etat.joueurs[cible.id].vie}}, auteur);
    }
    Objet& objet = etat.objets[cible.id];
    if (objet.carte->ligneType.find("Planeswalker") != std::string::npos) {  // npos = introuvable
        objet.compteurs["loyaute"] -= montant;
    } else {
        objet.degats += montant;
    }
    objet.sourcesDeDegats.push_back(source);
    return noter("degats", "degats_objet", {{"objet", source}, {"cible", cible.id}, {"montant", montant}, {"combat", combat ? 1 : 0}}, auteur);
}

int Operation::retirerDegats() {
    int cartes = 0;
    for (Objet& objet : etat.objets) {
        if (objet.degats > 0 || !objet.sourcesDeDegats.empty()) ++cartes;
        objet.degats = 0;
        objet.sourcesDeDegats.clear();
    }
    if (cartes == 0) return -1;
    return noter("retirer_degats", {{"cartes", cartes}});
}

int Operation::declarerAttaquants(JoueurId joueur, const std::vector<Lien>& liens) {
    const int racine = noter(liens.empty() ? "aucune_attaque" : "declarer_attaquants", {{"joueur", joueur}, {"nombre", static_cast<int>(liens.size())}});
    const int avant = cause;
    cause = racine;
    for (const Lien& lien : liens) {
        etat.combat.attaques.push_back(Attaque());
        Attaque& attaque = etat.combat.attaques.back();
        attaque.attaquant = lien.de;
        attaque.cible = lien.vers;
        noter("declarer_attaquant", lien.vers.joueur ? "attaquant_vers_joueur" : "attaquant_vers_objet", {{"joueur", joueur}, {"objet", lien.de}, {"cible", lien.vers.id}}, auteur);
    }
    cause = avant;
    return racine;
}

int Operation::declarerBloqueurs(JoueurId joueur, const std::vector<Lien>& liens) {
    const int racine = noter(liens.empty() ? "aucun_blocage" : "declarer_bloqueurs", {{"joueur", joueur}, {"nombre", static_cast<int>(liens.size())}});
    const int avant = cause;
    cause = racine;
    for (const Lien& lien : liens) {
        for (Attaque& attaque : etat.combat.attaques) {
            if (attaque.attaquant == lien.vers.id) attaque.bloqueurs.push_back(lien.de);
        }
        noter("declarer_bloqueur", "bloquer", {{"joueur", joueur}, {"objet", lien.de}, {"cible", lien.vers.id}}, auteur);
    }
    cause = avant;
    return racine;
}

int Operation::repartirDegats(JoueurId joueur, ObjetId attaquant, const std::vector<int>& quantites) {
    for (Attaque& attaque : etat.combat.attaques) {
        if (attaque.attaquant == attaquant) attaque.repartition = quantites;
    }
    return noter("repartir_degats", {{"joueur", joueur}, {"objet", attaquant}});
}

void Operation::viderReserves() {
    for (JoueurId id = 0; id < etat.nbJoueurs(); ++id) {
        const int perdu = etat.viderReserve(id);
        if (perdu > 0) noter("vider_reserve", {{"joueur", id}, {"mana", perdu}});
    }
}

int Operation::degager(JoueurId joueur) {
    const int degagees = etat.degagerTout(joueur);
    if (degagees == 0) return -1;
    return noter("degagement", {{"joueur", joueur}, {"cartes", degagees}});
}

int Operation::passerPriorite(JoueurId joueur) {
    ++etat.passesConsecutives;
    return noter("passer_priorite", {{"joueur", joueur}});
}

int Operation::empiler(JoueurId joueur, ObjetId objet, int x, const std::vector<Cible>& cibles, int mode) {
    ElementPile element;
    element.genre = GenreElement::Sort;
    element.source = objet;
    element.controleur = joueur;
    element.cause = cause;
    element.x = x;
    element.cibles = cibles;
    element.mode = mode;
    etat.deplacer(objet, Zone::Pile);
    etat.pile.push_back(element);
    etat.passesConsecutives = 0;
    etat.donnerPriorite(joueur);
    return noter("empiler", {{"joueur", joueur}, {"objet", objet}});
}

int Operation::cibler(JoueurId joueur, ObjetId source, const Cible& cible) {
    if (cible.joueur) return noter("cibler_joueur", {{"joueur", joueur}, {"objet", source}, {"cible", cible.id}});
    return noter("cibler_objet", {{"joueur", joueur}, {"objet", source}, {"cible", cible.id}});
}

int Operation::demanderChoix(GenreChoix genre, JoueurId joueur, const std::vector<int>& options, int min, int max, ObjetId source) {
    const char* regle = "choix_defausse";
    if (genre == GenreChoix::Surveillance) regle = "choix_surveillance";
    if (genre == GenreChoix::OuiNon) regle = "choix_oui_non";
    if (genre == GenreChoix::Mode) regle = "choix_mode";
    if (genre == GenreChoix::Ordre) regle = "choix_ordre";
    if (genre == GenreChoix::Legende) regle = "choix_legende";
    if (genre == GenreChoix::Fond) regle = "choix_fond";
    if (genre == GenreChoix::Cible) regle = "choix_cible";

    const int id = noter(regle, {{"joueur", joueur}, {"min", min}, {"max", max}, {"objet", source}});
    etat.choix.actif = true;
    etat.choix.genre = genre;
    etat.choix.joueur = joueur;
    etat.choix.options = options;
    etat.choix.min = min;
    etat.choix.max = max;
    etat.choix.source = source;
    etat.choix.cause = id;
    etat.joueurAttendu = joueur;
    return id;
}

int Operation::choixFait(const ChoixEnAttente& choix) {
    return noter("choix_fait", {{"joueur", choix.joueur}, {"genre", static_cast<int>(choix.genre)}, {"cartes", static_cast<int>(etat.dernierChoix.size())}});
}

int Operation::surveiller(JoueurId joueur, int nombre) {
    const std::vector<ObjetId>& bibliotheque = etat.joueurs[joueur].zone(Zone::Bibliotheque);
    std::vector<int> options;
    for (int i = static_cast<int>(bibliotheque.size()) - 1; i >= 0 && static_cast<int>(options.size()) < nombre; --i) {
        options.push_back(bibliotheque[i]);
    }
    return demanderChoix(GenreChoix::Surveillance, joueur, options, 0, options.size(), kAucunObjet);
}

int Operation::perdre(JoueurId joueur, const std::string& regle) {
    etat.joueurs[joueur].statut = StatutJoueur::Perdu;
    etat.joueurs[joueur].aPiocheAVide = false;
    return noter("perdre", regle, {{"joueur", joueur}, {"vie", etat.joueurs[joueur].vie}}, auteur);
}

int Operation::terminerPartie(JoueurId gagnant) {
    etat.partieTerminee = true;
    etat.vainqueur = gagnant;
    if (gagnant < 0) return noter("fin_de_partie", "partie_nulle", std::map<std::string, int>(), auteur);
    return noter("fin_de_partie", "victoire", {{"gagnant", gagnant}}, auteur);
}

int Operation::gagnerEnergie(JoueurId joueur, int quantite, ObjetId source) {
    etat.joueurs[joueur].energie += quantite;
    return noter("gagner_energie", {{"joueur", joueur}, {"objet", source}, {"energie", quantite}, {"total", etat.joueurs[joueur].energie}});
}

int Operation::declencher(ObjetId source, int capacite, JoueurId controleur) {
    Declencheur declencheur;
    declencheur.source = source;
    declencheur.capacite = capacite;
    declencheur.controleur = controleur;
    const int id = noter("declencher", {{"joueur", controleur}, {"objet", source}, {"capacite", capacite}});
    declencheur.cause = id;
    etat.declencheursEnAttente.push_back(declencheur);
    return id;
}

int Operation::empilerDeclencheur(int rang) {
    const Declencheur declencheur = etat.declencheursEnAttente[rang];
    etat.declencheursEnAttente.erase(etat.declencheursEnAttente.begin() + rang);
    etat.passesConsecutives = 0;

    ElementPile element;
    element.genre = GenreElement::CapaciteDeclenchee;
    element.source = declencheur.source;
    element.controleur = declencheur.controleur;
    element.capacite = declencheur.capacite;
    element.cause = declencheur.cause;
    etat.pile.push_back(element);
    const int avant = cause;
    cause = declencheur.cause;
    const int id = noter("empiler_declencheur", {{"joueur", declencheur.controleur}, {"objet", declencheur.source}});
    cause = avant;
    return id;
}

int Operation::activerCapacite(JoueurId joueur, ObjetId source, int capacite) {
    return noter("activer_capacite", {{"joueur", joueur}, {"objet", source}, {"capacite", capacite}});
}

int Operation::empilerCapacite(JoueurId joueur, ObjetId source, int capacite, const std::vector<Cible>& cibles) {
    ElementPile element;
    element.genre = GenreElement::CapaciteActivee;
    element.source = source;
    element.controleur = joueur;
    element.capacite = capacite;
    element.cause = cause;
    element.cibles = cibles;
    etat.pile.push_back(element);
    etat.passesConsecutives = 0;
    etat.donnerPriorite(joueur);
    return noter("empiler_capacite", {{"joueur", joueur}, {"objet", source}});
}

int Operation::ajouterEffet(const EffetContinu& modele) {
    EffetContinu effet = modele;
    effet.id = ++etat.horodatage;
    effet.horodatage = effet.id;
    etat.effets.push_back(effet);
    if (effet.genre == GenreEffet::Type) return noter("effet_type", {{"objet", effet.source}, {"cible", effet.cible}});
    if (effet.genre == GenreEffet::MotCle) return noter("effet_mot_cle", {{"objet", effet.source}, {"cible", effet.cible}});
    return noter("effet_continu", {{"objet", effet.source}, {"cible", effet.cible}, {"force", effet.force}, {"endurance", effet.endurance}});
}

int Operation::retirerEffetsDeFinDeTour() {
    std::vector<EffetContinu> restants;
    int retires = 0;
    for (const EffetContinu& effet : etat.effets) {
        if (effet.duree == DureeEffet::FinDuTour) ++retires;
        else restants.push_back(effet);
    }
    etat.effets = restants;
    if (retires == 0) return -1;
    return noter("fin_des_effets", {{"nombre", retires}});
}

int Operation::effetNonImplemente(ObjetId source, JoueurId controleur) {
    return noter("effet_non_implemente", "effet_non_implemente", {{"objet", source}, {"joueur", controleur}}, "arbitre");
}

int Operation::poserCompteur(ObjetId objet, const std::string& nom, int quantite, ObjetId source) {
    int& total = etat.objets[objet].compteurs[nom];
    total += quantite;
    if (nom == "loyaute") return noter("changer_loyaute", {{"objet", objet}, {"variation", quantite}, {"total", total}});
    return noter("poser_compteur", {{"objet", source}, {"cible", objet}, {"quantite", quantite}, {"total", total}, {"plus_un", nom == "+1/+1" ? 1 : 0}});
}

static Carte carteDeJeton(const std::string& nom) {
    Carte carte;
    carte.nom = nom;
    carte.ligneType = "Artifact Creature — " + nom;
    carte.force = "1";
    carte.endurance = "1";
    if (nom == "Thopter") {
        carte.texteOracle = "Flying";
        carte.motsCles.push_back("Flying");
    }
    return carte;
}

ObjetId Operation::creerJeton(JoueurId joueur, const std::string& nom, ObjetId source) {
    // une illustration au hasard ; tirée avec la graine de la partie, elle revient à l'identique quand on rejoue
    const std::vector<std::shared_ptr<const Carte>>& illustrations = Jetons::illustrations(nom);
    std::shared_ptr<const Carte> carte;
    if (illustrations.size() == 1) carte = illustrations[0];
    else if (illustrations.size() > 1) carte = illustrations[etat.tirer(static_cast<int>(illustrations.size()))];
    else carte = std::make_shared<const Carte>(carteDeJeton(nom));
    const ObjetId id = etat.creerObjet(carte, joueur, Zone::ChampDeBataille);
    etat.objets[id].jeton = true;
    etat.objets[id].entreEnJeuAuTour = etat.tour;
    noter("creer_jeton", {{"joueur", joueur}, {"objet", id}, {"cible", source}});
    return id;
}

int Operation::attacher(ObjetId objet, ObjetId cible) {
    etat.objets[objet].attacheA = cible;
    return noter("attacher", {{"objet", objet}, {"cible", cible}});
}

int Operation::detacher(ObjetId objet) {
    etat.objets[objet].attacheA = kAucunObjet;
    return noter("detacher", {{"objet", objet}});
}

int Operation::piloter(JoueurId joueur, ObjetId vehicule, const std::vector<int>& equipage) {
    const int racine = noter("piloter", {{"joueur", joueur}, {"objet", vehicule}, {"nombre", static_cast<int>(equipage.size())}});
    const int avant = cause;
    cause = racine;
    for (int creature : equipage) engager(joueur, creature, true);

    ElementPile element;
    element.genre = GenreElement::CapaciteActivee;
    element.source = vehicule;
    element.controleur = joueur;
    element.capacite = kCapaciteEquipage;
    element.cause = racine;
    etat.pile.push_back(element);
    etat.passesConsecutives = 0;
    etat.donnerPriorite(joueur);
    cause = avant;
    return racine;
}

int Operation::mulligan(JoueurId joueur) {
    std::vector<ObjetId> main = etat.joueurs[joueur].zone(Zone::Main);
    for (ObjetId carte : main) etat.deplacer(carte, Zone::Bibliotheque);
    etat.melanger(etat.joueurs[joueur].zone(Zone::Bibliotheque));

    int piochees = 0;
    while (piochees < etat.miseEnPlace.mainInitiale && etat.piocher(joueur) != kAucunObjet) ++piochees;
    const int nombre = ++etat.miseEnPlace.mulligans[joueur];
    return noter("mulligan", {{"joueur", joueur}, {"nombre", nombre}, {"cartes", piochees}});
}

int Operation::garderMain(JoueurId joueur, int fond) {
    return noter("garder_main", {{"joueur", joueur}, {"fond", fond}});
}

int Operation::mettreAuFond(JoueurId joueur, ObjetId objet) {
    etat.mettreAuFond(objet);
    return noter("surveillance_fond", {{"joueur", joueur}, {"objet", objet}});
}

int Operation::lancerSort(JoueurId joueur, ObjetId objet, int x) {
    return noter("lancer_sort", {{"joueur", joueur}, {"objet", objet}, {"x", x}});
}

int Operation::payerMana(JoueurId joueur, ObjetId objet, const std::vector<int>& depense) {
    etat.retirerMana(joueur, depense);
    std::map<std::string, int> parametres = {{"joueur", joueur}, {"objet", objet}, {"total", 0}};
    for (int i = 0; i < kNbMana; ++i) {
        if (depense[i] == 0) continue;
        parametres[symboleMana(static_cast<Mana>(i))] = depense[i];
        parametres["total"] += depense[i];
    }
    return noter("payer_mana", parametres);
}

int Operation::payerEnergie(JoueurId joueur, ObjetId objet, int quantite) {
    etat.joueurs[joueur].energie -= quantite;
    return noter("payer_energie", {{"joueur", joueur}, {"objet", objet}, {"energie", quantite}, {"reste", etat.joueurs[joueur].energie}});
}

int Operation::resoudreSommet() {
    const ElementPile element = etat.pile.back();
    etat.pile.pop_back();
    const int avant = cause;
    cause = element.cause;
    const int resolution = noter("resolution", {{"joueur", element.controleur}, {"objet", element.source}});
    cause = resolution;
    const std::string avantAuteur = auteur;
    auteur = "arbitre";
    if (arbitre != nullptr) arbitre->resoudre(etat, element, *this);
    auteur = avantAuteur;
    if (element.genre == GenreElement::Sort && etat.objets[element.source].zone == Zone::Pile) {
        const bool permanent = etat.objets[element.source].carte->estPermanent();
        deplacer(element.controleur, element.source, permanent ? Zone::ChampDeBataille : Zone::Cimetiere);
        const Carte& carte = *etat.objets[element.source].carte;
        const bool aura = carte.ligneType.find("Aura") != std::string::npos;  // npos = introuvable
        if (aura && permanent && !element.cibles.empty() && !element.cibles[0].joueur) attacher(element.source, element.cibles[0].id);
    }
    cause = avant;
    return resolution;
}

int Operation::finEtape(JoueurId joueur) {
    return noter("fin_d_etape", {{"joueur", joueur}, {"etape", static_cast<int>(etat.etape)}});
}

int Operation::entrerEtape(Etape etape) {
    etat.etape = etape;
    return noter("debut_etape", {{"joueur", etat.joueurActif}, {"tour", etat.tour}, {"etape", static_cast<int>(etape)}});
}

int Operation::sauterPioche(JoueurId joueur) {
    return noter("pioche_sautee", {{"joueur", joueur}});
}

int Operation::finDuTour(JoueurId joueur) {
    etat.finDuTour();
    return noter("fin_du_tour", {{"joueur", joueur}, {"tour", etat.tour}, {"joueurActif", etat.joueurActif}});
}

}
