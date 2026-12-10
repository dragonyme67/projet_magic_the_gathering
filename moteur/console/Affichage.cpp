#include "Affichage.hpp"

#include <string>

using namespace magic;

namespace {

std::string etiquette(const Objet& objet, bool avecCout) {
    const Carte& carte = *objet.carte;
    std::string texte = "[" + std::to_string(objet.id) + "] " + carte.nomAffiche();
    if (avecCout && !carte.coutMana.empty()) texte += " " + carte.coutMana;
    if (!carte.force.empty() || !carte.endurance.empty()) texte += "  " + carte.force + "/" + carte.endurance;
    if (objet.engage) texte += "  (engagé)";
    if (objet.jeton) texte += "  (jeton)";
    if (objet.attacheA != kAucunObjet) texte += "  (attaché à [" + std::to_string(objet.attacheA) + "])";
    for (const auto& compteur : objet.compteurs) {
        if (compteur.second != 0) texte += "  [" + compteur.first + " : " + std::to_string(compteur.second) + "]";
    }
    if (objet.degats > 0) texte += "  (" + std::to_string(objet.degats) + " dégâts)";
    return texte;
}

// une option du choix en attente : une carte, sauf pour oui/non, mode (valeurs 0, 1…) et ordre (rang d'un déclencheur en attente)
std::string libelleOption(const Etat& etat, int option) {
    const ChoixEnAttente& choix = etat.choix;
    const std::string numero = "[" + std::to_string(option) + "] ";
    if (choix.genre == GenreChoix::OuiNon) return numero + (option == 1 ? "oui" : "non");
    if (choix.genre == GenreChoix::Mode) {
        const bool fabrication = etat.objetValide(choix.source) && etat.objets[choix.source].carte->texteOracle.find("Fabricate") != std::string::npos;
        if (fabrication) return numero + (option == 0 ? "mettre des compteurs +1/+1" : "créer des jetons Servo");
        return numero + "mode " + std::to_string(option + 1);
    }
    if (choix.genre == GenreChoix::Ordre) {
        const Declencheur& declencheur = etat.declencheursEnAttente[option];
        return numero + "capacité déclenchée de " + etat.objets[declencheur.source].carte->nomAffiche();
    }
    return etiquette(etat.objets[option], true);
}

void afficherJoueur(std::ostream& sortie, const Etat& etat, JoueurId id) {
    const Joueur& joueur = etat.joueurs[id];
    const bool actif = id == etat.joueurActif;

    sortie << (actif ? "▶ " : "  ") << joueur.nom << " — " << joueur.vie << " PV · bibliothèque "
           << joueur.zone(Zone::Bibliotheque).size() << " · cimetière " << joueur.zone(Zone::Cimetiere).size()
           << " · exil " << joueur.zone(Zone::Exil).size() << '\n';

    std::string reserve;
    for (int i = 0; i < kNbMana; ++i) {
        if (joueur.reserve[i] > 0) reserve += " " + std::to_string(joueur.reserve[i]) + "{" + symboleMana(static_cast<Mana>(i)) + "}";
    }
    if (!reserve.empty()) sortie << "     réserve de mana :" << reserve << '\n';
    if (joueur.energie > 0) sortie << "     énergie : " << joueur.energie << '\n';

    const std::vector<ObjetId>& champ = joueur.zone(Zone::ChampDeBataille);
    sortie << "     champ de bataille (" << champ.size() << ")\n";
    for (ObjetId o : champ) sortie << "       " << etiquette(etat.objets[o], false) << '\n';

    const std::vector<ObjetId>& main = joueur.zone(Zone::Main);
    if (id == etat.joueurAttendu) {
        sortie << "     main (" << main.size() << ")\n";
        for (ObjetId o : main) sortie << "       " << etiquette(etat.objets[o], true) << '\n';
    } else {
        sortie << "     main : " << main.size() << " cartes (cachées)\n";
    }
}

}

void afficherEtat(std::ostream& sortie, const Etat& etat) {
    sortie << "\n══════ Tour " << etat.tour << " · au tour de " << etat.joueurs[etat.joueurActif].nom
           << " · " << (etat.miseEnPlace.active ? "mise en place" : std::string("étape ") + nomEtape(etat.etape)) << " ══════\n";
    for (JoueurId id = 0; id < etat.nbJoueurs(); ++id) {
        if (id != etat.joueurActif) afficherJoueur(sortie, etat, id);
    }
    afficherJoueur(sortie, etat, etat.joueurActif);
    sortie << "\n  pile (" << etat.pile.size() << ")" << (etat.pile.empty() ? "" : " — sommet en premier") << '\n';
    for (int i = static_cast<int>(etat.pile.size()) - 1; i >= 0; --i) {
        sortie << "       " << etiquette(etat.objets[etat.pile[i].source], true) << "  (" << etat.joueurs[etat.pile[i].controleur].nom << ")\n";
    }
    sortie << "  priorité : " << etat.joueurs[etat.joueurAvecPriorite].nom << '\n';
    if (etat.miseEnPlace.active) {
        sortie << "  MISE EN PLACE : " << etat.joueurs[etat.miseEnPlace.decideur].nom << " garde sa main (« garder ») ou fait un mulligan (« mulligan »)\n";
    }
    if (!etat.declencheursEnAttente.empty()) sortie << "  déclencheurs en attente : " << etat.declencheursEnAttente.size() << '\n';
    if (!etat.combat.attaques.empty()) {
        sortie << "  combat :\n";
        for (const Attaque& attaque : etat.combat.attaques) {
            sortie << "       [" << attaque.attaquant << "] " << etat.objets[attaque.attaquant].carte->nomAffiche() << " attaque "
                   << (attaque.cible.joueur ? etat.joueurs[attaque.cible.id].nom : etat.objets[attaque.cible.id].carte->nomAffiche());
            for (ObjetId bloqueur : attaque.bloqueurs) sortie << " · bloqué par [" << bloqueur << "] " << etat.objets[bloqueur].carte->nomAffiche();
            sortie << '\n';
        }
    }
    if (etat.declaration != Declaration::Aucune) {
        sortie << "  DÉCLARATION ATTENDUE : " << etat.joueurs[etat.joueurAttendu].nom << " déclare ses "
               << (etat.declaration == Declaration::Attaquants ? "attaquants" : "bloqueurs") << '\n';
    }
    if (etat.choix.actif) {
        sortie << "  CHOIX EN ATTENTE : " << etat.joueurs[etat.choix.joueur].nom << " choisit entre " << etat.choix.min << " et "
               << etat.choix.max << " parmi :\n";
        for (int option : etat.choix.options) sortie << "       " << libelleOption(etat, option) << '\n';
    }
}

void afficherZone(std::ostream& sortie, const Etat& etat, JoueurId joueur, Zone zone) {
    const std::vector<ObjetId>& contenu = etat.joueurs[joueur].zone(zone);
    sortie << etat.joueurs[joueur].nom << " — " << nomZone(zone) << " (" << contenu.size() << ")\n";
    for (ObjetId o : contenu) sortie << "  " << etiquette(etat.objets[o], true) << '\n';
}

void afficherCarte(std::ostream& sortie, const Objet& objet) {
    const Carte& carte = *objet.carte;
    sortie << "[" << objet.id << "] " << carte.nomAffiche();
    if (!carte.coutMana.empty()) sortie << "  " << carte.coutMana;
    sortie << "\n  " << carte.typeAffiche();
    if (!carte.force.empty() || !carte.endurance.empty()) sortie << "  " << carte.force << "/" << carte.endurance;
    sortie << '\n';
    if (!carte.texteAffiche().empty()) sortie << "  " << carte.texteAffiche() << '\n';
}

void afficherAide(std::ostream& sortie) {
    sortie << "Les commandes s'appliquent au joueur attendu. <id> est le numéro entre [crochets].\n"
              "  jouer <id>                 (j)  joue un terrain de la main (un par tour)\n"
              "  lancer <id> [x=N] [mode=N] [cibles]  (l)  lance un sort ; cible = n° de carte ou j1 / j2 (un joueur)\n"
              "  attaquer <ids…> [vers j2|<id>] (a)  déclare les attaquants (aucun id : on n'attaque pas)\n"
              "  bloquer <bloqueur>:<attaquant>… (b) déclare les bloqueurs (sans argument : aucun blocage)\n"
              "  repartir <attaquant> <n…>       répartit les dégâts : un nombre par bloqueur, puis le surplus piétiné\n"
              "  piloter <véhicule> <créatures…>  engage l'équipage : le véhicule devient une créature jusqu'à la fin du tour\n"
              "  activer <id> <n°> [x=N] [cibles]  active la capacité n° d'un permanent (voir « capacites <id> »)\n"
              "  capacites <id>                  les capacités lues dans le texte de la carte\n"
              "  cibles <id> [mode]              les cibles légales de chaque « target » du sort\n"
              "  choisir <ids…>             (ch) répond à la décision en attente (défausse, surveillance…)\n"
              "  mana <id> [mana] [n°]      (m)  engage une source de mana ; W U B R G C si plusieurs choix ; n° = capacité de mana (0 par défaut)\n"
              "  passer                     (n)  passe la priorité (deux passes de suite : on résout la pile ou on change d'étape)\n"
              "  carte <id>                 (c)  détail d'une carte\n"
              "  voir <zone> [joueur]       (v)  contenu d'une zone (cimetière, exil…)\n"
              "  journal [n]                     les n derniers événements (10 par défaut)\n"
              "  expliquer <n°>             (x)  la chaîne de causes d'un événement du journal\n"
              "  jusqua <étape>                  passe la priorité des deux joueurs jusqu'à l'étape (s'arrête si la pile ou une décision attend)\n"
              "  resoudre                        les deux joueurs passent : le sommet de la pile se résout\n"
              "  mulligan / garder               mise en place : nouvelle main de 7 cartes, ou garder sa main\n"
              "  sauvegarde                      graine et nombre d'actions jouées\n"
              "  abandonner                      abandonne la partie\n"
              "  etat                            réaffiche la partie\n"
              "  bac                             active ou désactive le bac à sable\n"
              "  aide                       (?)  cette aide\n"
              "  quitter                    (q)  quitte la partie\n"
              "Bac à sable seulement :\n"
              "  piocher                    (p)  pioche une carte\n"
              "  deplacer <id> <zone>       (d)  zone : bibliotheque, main, champ, cimetiere, exil\n"
              "  engager <id>               (e)  engage une carte, sans mana\n"
              "  degager <id>               (g)  dégage une carte\n"
              "  vie <n> [joueur]                gagne n PV (négatif pour en perdre) ; joueur = nom ou 1/2\n"
              "  empiler <id>                    met la carte sur la pile\n"
              "  surveiller <n>                  surveillance de n cartes\n"
              "  fin                        (f)  fin du tour\n";
}
