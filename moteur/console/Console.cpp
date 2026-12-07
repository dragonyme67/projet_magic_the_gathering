#include "Console.hpp"

#include <cctype>
#include <iostream>
#include <sstream>

#include "Affichage.hpp"
#include "magic/Capacite.hpp"
#include "magic/Explicateur.hpp"

using namespace magic;

namespace {

struct NomDeZone {
    const char* nom;
    Zone zone;
};

const NomDeZone kNomsDeZones[] = {
    {"bibliotheque", Zone::Bibliotheque}, {"bibliothèque", Zone::Bibliotheque}, {"biblio", Zone::Bibliotheque},
    {"main", Zone::Main},
    {"champ", Zone::ChampDeBataille}, {"champ_de_bataille", Zone::ChampDeBataille},
    {"cimetiere", Zone::Cimetiere}, {"cimetière", Zone::Cimetiere},
    {"exil", Zone::Exil},
    {"pile", Zone::Pile},
};

std::string minuscules(std::string texte) {
    const int taille = texte.size();
    for (int i = 0; i < taille; ++i) {
        texte[i] = std::tolower(static_cast<unsigned char>(texte[i]));
    }
    return texte;
}

// « 12x » refusé
bool lireEntier(const std::string& texte, int& valeur) {
    std::istringstream flux(texte);
    char reste;
    return (flux >> valeur) && !(flux >> reste);
}

// Zone::Nombre si inconnue
Zone zoneNommee(const std::string& texte) {
    const std::string cle = minuscules(texte);
    for (const NomDeZone& n : kNomsDeZones) {
        if (cle == n.nom) return n.zone;
    }
    return Zone::Nombre;
}

// nom ou rang (1, 2) ; -1 si introuvable
JoueurId joueurNomme(const Etat& etat, const std::string& texte) {
    int rang = 0;
    if (lireEntier(texte, rang)) {
        if (rang >= 1 && rang <= etat.nbJoueurs()) return rang - 1;
        return -1;
    }
    for (JoueurId id = 0; id < etat.nbJoueurs(); ++id) {
        if (minuscules(etat.joueurs[id].nom) == minuscules(texte)) return id;
    }
    return -1;
}

// cachées : bibliothèques et main de l'autre joueur (celui qui n'est pas attendu)
bool zoneCachee(const Etat& etat, JoueurId proprietaire, Zone zone) {
    if (zone == Zone::Bibliotheque) return true;
    return zone == Zone::Main && proprietaire != etat.joueurAttendu;
}

}

Console::Console(Game& jeu) : jeu_(jeu) {}

void Console::run() {
    if (!jeu_.enCours()) jeu_.lancer();

    std::cout << "Graine " << jeu_.graine()
              << " (relancer avec cette graine pour rejouer le même mélange)\n";
    for (const Evenement& e : jeu_.journal()) std::cout << "  • " << e.texte << '\n';
    afficherEtat(std::cout, jeu_.etat());
    std::cout << "\nTapez « aide » pour la liste des commandes.\n";

    std::string ligne;
    while (true) {
        const Etat& etat = jeu_.etat();
        std::cout << '\n' << etat.joueurs[etat.joueurAttendu].nom << "> " << std::flush;
        if (!std::getline(std::cin, ligne)) break;  // Ctrl+D

        std::istringstream flux(ligne);
        std::string commande;
        flux >> commande;
        if (commande.empty()) continue;

        std::vector<std::string> args;
        std::string mot;
        while (flux >> mot) args.push_back(mot);

        if (!traiter(minuscules(commande), args)) break;
    }
    std::cout << "\nPartie terminée.\n";
}

bool Console::traiter(const std::string& commande, const std::vector<std::string>& args) {
    if (commande == "quitter" || commande == "q") return false;

    if (commande == "aide" || commande == "?") afficherAide(std::cout);
    else if (commande == "etat") afficherEtat(std::cout, jeu_.etat());
    else if (commande == "piocher" || commande == "p") appliquer(Action::piocher());
    else if (commande == "jouer" || commande == "j") jouer(args);
    else if (commande == "deplacer" || commande == "d") deplacer(args);
    else if (commande == "mana" || commande == "m") mana(args);
    else if (commande == "bac") bac();
    else if (commande == "engager" || commande == "e") engager(args, true);
    else if (commande == "degager" || commande == "g") engager(args, false);
    else if (commande == "vie") vie(args);
    else if (commande == "fin" || commande == "f") appliquer(Action::finDuTour());
    else if (commande == "passer" || commande == "phase" || commande == "n") appliquer(Action::passerPriorite());
    else if (commande == "lancer" || commande == "l") lancer(args);
    else if (commande == "abandonner") appliquer(Action::abandonner());
    else if (commande == "jusqua") jusqua(args);
    else if (commande == "resoudre") {
        const Resultat resultat = jeu_.resoudrePile();
        for (const Evenement& e : resultat.evenements) std::cout << "  [" << e.id << "] " << e.texte << '\n';
        afficherEtat(std::cout, jeu_.etat());
    }
    else if (commande == "mulligan") appliquer(Action::mulligan());
    else if (commande == "garder") appliquer(Action::garderMain());
    else if (commande == "sauvegarde") sauvegarde();
    else if (commande == "attaquer" || commande == "a") attaquer(args);
    else if (commande == "bloquer" || commande == "b") bloquer(args);
    else if (commande == "repartir") repartir(args);
    else if (commande == "piloter") piloter(args);
    else if (commande == "activer") activer(args);
    else if (commande == "capacites") capacites(args);
    else if (commande == "cibles") cibles(args);
    else if (commande == "choisir" || commande == "ch") choisir(args);
    else if (commande == "surveiller") surveiller(args);
    else if (commande == "empiler") empiler(args);
    else if (commande == "carte" || commande == "c") carte(args);
    else if (commande == "voir" || commande == "v") voir(args);
    else if (commande == "journal") journal(args);
    else if (commande == "expliquer" || commande == "x") expliquer(args);
    else std::cout << "Commande inconnue : " << commande << " (tapez « aide »)\n";

    return true;
}

void Console::jouer(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 1, "jouer <id>")) return;

    ObjetId id = kAucunObjet;
    if (lireObjet(args[0], id)) appliquer(Action::jouerTerrain(id));
}

void Console::deplacer(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 2, "deplacer <id> <zone>")) return;

    const Zone zone = zoneNommee(args[1]);
    if (zone == Zone::Nombre) {
        std::cout << "Zone inconnue : " << args[1] << " (bibliotheque, main, champ, cimetiere, exil, pile)\n";
        return;
    }
    ObjetId id = kAucunObjet;
    if (lireObjet(args[0], id)) appliquer(Action::deplacer(id, zone));
}

void Console::engager(const std::vector<std::string>& args, bool engage) {
    if (!argumentsSuffisants(args, 1, "engager <id>  |  degager <id>")) return;

    ObjetId id = kAucunObjet;
    if (!lireObjet(args[0], id)) return;
    if (engage) appliquer(Action::engager(id));
    else appliquer(Action::degager(id));
}

// lancer <id> [x=N] [mode=N] [cible...] : une cible = n° de carte, ou j1 / j2 pour un joueur
void Console::lancer(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 1, "lancer <id> [x=N] [mode=N] [cibles : <id carte> ou j1 / j2]")) return;

    ObjetId id = kAucunObjet;
    if (!lireObjet(args[0], id)) return;
    Action action = Action::lancerSort(id);
    const int nombre = args.size();
    for (int i = 1; i < nombre; ++i) {
        const std::string& mot = args[i];
        int valeur = 0;
        if (mot.substr(0, 2) == "x=" && lireEntier(mot.substr(2), valeur)) {
            action.x = valeur;
        } else if (mot.substr(0, 5) == "mode=" && lireEntier(mot.substr(5), valeur)) {
            action.mode = valeur;
        } else if (mot.substr(0, 1) == "j" && lireEntier(mot.substr(1), valeur)) {
            action.cibles.push_back(Cible::deJoueur(valeur - 1));
        } else if (lireEntier(mot, valeur)) {
            action.cibles.push_back(Cible::deObjet(valeur));
        } else {
            std::cout << "Argument inconnu : " << mot << '\n';
            return;
        }
    }
    appliquer(action);
}

// attaquer <ids...> [vers j2 | vers <id d'un planeswalker>] : par défaut, l'adversaire
void Console::attaquer(const std::vector<std::string>& args) {
    const Etat& etat = jeu_.etat();
    Cible vers = Cible::deJoueur((etat.joueurActif + 1) % etat.nbJoueurs());
    Action action = Action::declarerAttaquants(std::vector<Lien>());
    const int nombre = args.size();
    for (int i = 0; i < nombre; ++i) {
        int valeur = 0;
        if (args[i] == "vers" && i + 1 < nombre) {
            const std::string& mot = args[i + 1];
            if (mot.substr(0, 1) == "j" && lireEntier(mot.substr(1), valeur)) vers = Cible::deJoueur(valeur - 1);
            else if (lireEntier(mot, valeur)) vers = Cible::deObjet(valeur);
            ++i;
        } else if (lireEntier(args[i], valeur)) {
            Lien lien;
            lien.de = valeur;
            action.liens.push_back(lien);
        } else {
            std::cout << "Argument inconnu : " << args[i] << '\n';
            return;
        }
    }
    for (Lien& lien : action.liens) lien.vers = vers;
    appliquer(action);
}

// bloquer <bloqueur>:<attaquant> ... (sans argument : aucun blocage)
void Console::bloquer(const std::vector<std::string>& args) {
    Action action = Action::declarerBloqueurs(std::vector<Lien>());
    for (const std::string& mot : args) {
        const int taille = mot.size();
        int deux = -1;
        for (int i = 0; i < taille; ++i) {
            if (mot[i] == ':') deux = i;
        }
        int bloqueur = 0;
        int attaquant = 0;
        if (deux < 0 || !lireEntier(mot.substr(0, deux), bloqueur) || !lireEntier(mot.substr(deux + 1), attaquant)) {
            std::cout << "Format attendu : <bloqueur>:<attaquant> (« " << mot << " » invalide)\n";
            return;
        }
        Lien lien;
        lien.de = bloqueur;
        lien.vers = Cible::deObjet(attaquant);
        action.liens.push_back(lien);
    }
    appliquer(action);
}

void Console::repartir(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 2, "repartir <attaquant> <dégâts par bloqueur…> <surplus piétiné>")) return;

    ObjetId attaquant = kAucunObjet;
    if (!lireObjet(args[0], attaquant)) return;
    std::vector<int> quantites;
    for (int i = 1; i < static_cast<int>(args.size()); ++i) {
        int valeur = 0;
        if (!lireEntier(args[i], valeur)) {
            std::cout << "Nombre invalide : " << args[i] << '\n';
            return;
        }
        quantites.push_back(valeur);
    }
    appliquer(Action::repartirDegats(attaquant, quantites));
}

// activer <id> <n° de capacité> [x=N] [cibles : n° de carte ou j1 / j2]
void Console::activer(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 2, "activer <id> <n° de capacité> [x=N] [cibles]")) return;

    ObjetId id = kAucunObjet;
    int rang = 0;
    if (!lireObjet(args[0], id)) return;
    if (!lireEntier(args[1], rang)) {
        std::cout << "Numéro de capacité invalide : " << args[1] << '\n';
        return;
    }
    Action action = Action::activerCapacite(id, rang);
    const int nombre = args.size();
    for (int i = 2; i < nombre; ++i) {
        int valeur = 0;
        if (args[i].substr(0, 2) == "x=" && lireEntier(args[i].substr(2), valeur)) action.x = valeur;
        else if (args[i].substr(0, 1) == "j" && lireEntier(args[i].substr(1), valeur)) action.cibles.push_back(Cible::deJoueur(valeur - 1));
        else if (lireEntier(args[i], valeur)) action.cibles.push_back(Cible::deObjet(valeur));
        else {
            std::cout << "Argument inconnu : " << args[i] << '\n';
            return;
        }
    }
    appliquer(action);
}

void Console::capacites(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 1, "capacites <id>")) return;

    ObjetId id = kAucunObjet;
    if (!lireObjet(args[0], id)) return;
    const Etat& etat = jeu_.etat();
    const Objet& objet = etat.objets[id];
    if (zoneCachee(etat, objet.proprietaire, objet.zone)) {
        std::cout << "Information cachée.\n";
        return;
    }
    for (const Capacite& capacite : lireCapacites(*objet.carte)) {
        const char* genre = capacite.genre == GenreCapacite::Activee ? "activée" : capacite.genre == GenreCapacite::Mana ? "mana" : capacite.genre == GenreCapacite::Loyaute ? "loyauté" : "déclenchée";
        std::cout << "  " << capacite.indice << " (" << genre << (capacite.supportee ? "" : ", non gérée") << ") " << capacite.texte << '\n';
    }
}

void Console::cibles(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 1, "cibles <id> [mode]")) return;

    ObjetId id = kAucunObjet;
    if (!lireObjet(args[0], id)) return;
    int mode = 0;
    if (args.size() > 1 && !lireEntier(args[1], mode)) {
        std::cout << "Mode invalide : " << args[1] << '\n';
        return;
    }

    const Etat& etat = jeu_.etat();
    const std::vector<std::vector<Cible>> parCible = jeu_.ciblesPossibles(etat.joueurAttendu, id, mode);
    if (parCible.empty()) std::cout << "Ce sort n'a pas de cible.\n";
    const int nombre = parCible.size();
    for (int i = 0; i < nombre; ++i) {
        std::cout << "  cible " << i + 1 << " :";
        for (const Cible& cible : parCible[i]) {
            if (cible.joueur) std::cout << " j" << cible.id + 1 << " (" << etat.joueurs[cible.id].nom << ")";
            else std::cout << " " << cible.id << " (" << etat.objets[cible.id].carte->nomAffiche() << ")";
        }
        std::cout << '\n';
    }
}

void Console::choisir(const std::vector<std::string>& args) {
    Action action = Action::choisir(std::vector<int>());
    for (const std::string& mot : args) {
        int valeur = 0;
        if (!lireEntier(mot, valeur)) {
            std::cout << "Nombre invalide : " << mot << '\n';
            return;
        }
        action.choix.push_back(valeur);
    }
    appliquer(action);
}

void Console::surveiller(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 1, "surveiller <n>")) return;

    int nombre = 0;
    if (!lireEntier(args[0], nombre)) {
        std::cout << "Nombre invalide : " << args[0] << '\n';
        return;
    }
    appliquer(Action::surveiller(nombre));
}

void Console::empiler(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 1, "empiler <id>")) return;

    ObjetId id = kAucunObjet;
    if (lireObjet(args[0], id)) appliquer(Action::empiler(id));
}

// mana <id> [couleur] [n° de capacité de mana]
void Console::mana(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 1, "mana <id> [W|U|B|R|G|C] [n° de capacité de mana]")) return;

    ObjetId id = kAucunObjet;
    if (!lireObjet(args[0], id)) return;
    Mana couleur = Mana::Nombre;
    int rang = 0;
    for (int i = 1; i < static_cast<int>(args.size()); ++i) {
        std::string symbole = args[i];
        for (char& c : symbole) c = std::toupper(static_cast<unsigned char>(c));
        if (manaDepuisSymbole(symbole, couleur)) continue;
        if (!lireEntier(args[i], rang)) {
            std::cout << "Mana ou numéro inconnu : " << args[i] << " (W, U, B, R, G, C)\n";
            return;
        }
    }
    appliquer(Action::activerCapaciteMana(id, couleur, rang));
}

// piloter <véhicule> <créatures de l'équipage…>
void Console::piloter(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 1, "piloter <véhicule> <créatures…>")) return;

    ObjetId vehicule = kAucunObjet;
    if (!lireObjet(args[0], vehicule)) return;
    std::vector<int> equipage;
    for (int i = 1; i < static_cast<int>(args.size()); ++i) {
        ObjetId creature = kAucunObjet;
        if (!lireObjet(args[i], creature)) return;
        equipage.push_back(creature);
    }
    appliquer(Action::piloter(vehicule, equipage));
}

// affiche la graine et les actions jouées : de quoi rejouer la partie
void Console::sauvegarde() {
    const Sauvegarde sauvegarde = jeu_.sauvegarde();
    std::cout << "graine " << sauvegarde.graine << " · " << sauvegarde.actions.size() << " action(s) jouée(s) : relancer avec cette graine et les mêmes actions redonne la même partie\n";
}

// jusqua <étape> : entretien, pioche, principale1, combat, attaquants, bloqueurs, degats, finc, principale2, fin
void Console::jusqua(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 1, "jusqua <entretien|pioche|principale1|combat|attaquants|bloqueurs|degats|finc|principale2|fin>")) return;

    const std::string noms[] = {"entretien", "pioche", "principale1", "combat", "attaquants", "bloqueurs", "degats", "finc", "principale2", "fin"};
    const Etape etapes[] = {Etape::Entretien, Etape::Pioche, Etape::Principale1, Etape::DebutCombat, Etape::Attaquants, Etape::Bloqueurs, Etape::Degats, Etape::FinCombat, Etape::Principale2, Etape::Fin};
    for (int i = 0; i < 10; ++i) {
        if (minuscules(args[0]) != noms[i]) continue;
        const Resultat resultat = jeu_.avancerJusqua(etapes[i]);
        for (const Evenement& e : resultat.evenements) std::cout << "  [" << e.id << "] " << e.texte << '\n';
        afficherEtat(std::cout, jeu_.etat());
        return;
    }
    std::cout << "Étape inconnue : " << args[0] << '\n';
}

void Console::bac() {
    const bool actif = !jeu_.etat().modeBac;
    jeu_.modeBac(actif);
    std::cout << (actif ? "Bac à sable activé : piocher, deplacer, engager, degager, vie et fin sont permis.\n"
                        : "Bac à sable désactivé.\n");
}

void Console::vie(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 1, "vie <n> [joueur]")) return;

    int delta = 0;
    if (!lireEntier(args[0], delta)) {
        std::cout << "Nombre invalide : " << args[0] << '\n';
        return;
    }

    const Etat& etat = jeu_.etat();
    JoueurId cible = etat.joueurActif;
    if (args.size() > 1) {
        cible = joueurNomme(etat, args[1]);
        if (cible < 0) {
            std::cout << "Joueur inconnu : " << args[1] << '\n';
            return;
        }
    }
    appliquer(Action::changerVie(cible, delta));
}

void Console::carte(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 1, "carte <id>")) return;

    ObjetId id = kAucunObjet;
    if (!lireObjet(args[0], id)) return;

    const Etat& etat = jeu_.etat();
    const Objet& objet = etat.objets[id];
    if (zoneCachee(etat, objet.proprietaire, objet.zone)) std::cout << "Information cachée.\n";
    else afficherCarte(std::cout, objet);
}

void Console::voir(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 1, "voir <zone> [joueur]")) return;

    const Zone zone = zoneNommee(args[0]);
    if (zone == Zone::Nombre) {
        std::cout << "Zone inconnue : " << args[0] << '\n';
        return;
    }

    const Etat& etat = jeu_.etat();
    JoueurId proprietaire = etat.joueurActif;
    if (args.size() > 1) {
        proprietaire = joueurNomme(etat, args[1]);
        if (proprietaire < 0) {
            std::cout << "Joueur inconnu : " << args[1] << '\n';
            return;
        }
    }

    if (zoneCachee(etat, proprietaire, zone)) std::cout << "Information cachée.\n";
    else afficherZone(std::cout, etat, proprietaire, zone);
}

void Console::journal(const std::vector<std::string>& args) {
    int voulu = 10;
    if (!args.empty() && !lireEntier(args[0], voulu)) {
        std::cout << "Nombre invalide : " << args[0] << '\n';
        return;
    }

    const std::vector<Evenement>& evenements = jeu_.journal();
    const int total = evenements.size();
    int debut = total - voulu;
    if (debut < 0) debut = 0;
    for (int i = debut; i < total; ++i) {
        std::cout << "  [" << evenements[i].id << "] " << evenements[i].texte << '\n';
    }
}

void Console::expliquer(const std::vector<std::string>& args) {
    if (!argumentsSuffisants(args, 1, "expliquer <n° d'événement>")) return;

    int id = 0;
    const std::vector<Evenement>& evenements = jeu_.journal();
    if (!lireEntier(args[0], id) || id < 0 || id >= static_cast<int>(evenements.size())) {
        std::cout << "Événement inconnu : " << args[0] << '\n';
        return;
    }
    for (int cause : Explicateur::chaine(evenements, id)) {
        std::cout << "  [" << cause << "] " << evenements[cause].texte;
        if (!evenements[cause].cr.empty()) std::cout << " (CR " << evenements[cause].cr << ")";
        std::cout << '\n';
    }
}

void Console::appliquer(const Action& action) {
    const JoueurId joueur = jeu_.etat().joueurAttendu;
    const Resultat resultat = jeu_.appliquer(joueur, action);

    for (const Evenement& e : resultat.evenements) std::cout << "  [" << e.id << "] " << e.texte << '\n';
    if (!resultat.accepte) {
        std::cout << "Refusé (" << resultat.regle << ") : " << resultat.refus << '\n';
        return;
    }
    if (resultat.partieTerminee) std::cout << "  *** PARTIE TERMINÉE" << (resultat.vainqueur >= 0 ? " : " + jeu_.etat().joueurs[resultat.vainqueur].nom + " gagne" : " (nulle)") << " ***\n";
    afficherEtat(std::cout, jeu_.etat());
}

bool Console::argumentsSuffisants(const std::vector<std::string>& args, int minimum,
                                  const char* usage) const {
    const int nombre = args.size();
    if (nombre >= minimum) return true;
    std::cout << "Usage : " << usage << '\n';
    return false;
}

bool Console::lireObjet(const std::string& texte, ObjetId& id) const {
    int valeur = 0;
    if (!lireEntier(texte, valeur) || !jeu_.etat().objetValide(valeur)) {
        std::cout << "Carte inconnue : " << texte << '\n';
        return false;
    }
    id = valeur;
    return true;
}
