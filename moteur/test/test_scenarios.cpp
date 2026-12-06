// Lance des scénarios écrits en texte : des faits de départ, des actions et ce qu'on attend (voir test/scenarios/LISEZMOI.txt)
// Usage : test_scenarios fichier.scn ...

#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

#include "Test.hpp"
#include "Tools.hpp"
#include "magic/ArbitreBasique.hpp"
#include "magic/Explicateur.hpp"

static std::string fichierCourant;
static int ligneCourante = 0;
static std::map<std::string, int> reglesVues;

static void echec(const std::string& message) {
    verifier(false, fichierCourant + ":" + std::to_string(ligneCourante) + " : " + message);
}

static std::vector<std::string> mots(const std::string& ligne) {
    std::vector<std::string> resultat;
    std::istringstream flux(ligne);
    std::string mot;
    while (flux >> mot) resultat.push_back(mot);
    return resultat;
}

static std::string rogner(const std::string& texte) {
    int debut = 0;
    int fin = texte.size();
    while (debut < fin && texte[debut] == ' ') ++debut;
    while (fin > debut && texte[fin - 1] == ' ') --fin;
    return texte.substr(debut, fin - debut);
}

static std::vector<std::string> separer(const std::string& texte, char sep) {
    std::vector<std::string> morceaux;
    std::string courant;
    for (char c : texte) {
        if (c == sep) {
            morceaux.push_back(rogner(courant));
            courant.clear();
        } else {
            courant += c;
        }
    }
    morceaux.push_back(rogner(courant));
    return morceaux;
}

static int joueurNomme(const std::string& nom) {
    if (nom == "alice") return 0;
    if (nom == "bob") return 1;
    return -1;
}

static bool zoneNommee(const std::string& nom, magic::Zone& zone) {
    const std::string noms[] = {"bibliotheque", "main", "champ", "cimetiere", "exil", "pile", "disparu"};
    for (int i = 0; i < 7; ++i) {
        if (nom == noms[i]) {
            zone = static_cast<magic::Zone>(i);
            return true;
        }
    }
    return false;
}

static bool etapeNommee(const std::string& nom, magic::Etape& etape) {
    const std::string noms[] = {"degagement", "entretien", "pioche", "principale1", "debut_combat", "attaquants", "bloqueurs", "degats_initiative", "degats", "fin_combat", "principale2", "fin", "nettoyage"};
    for (int i = 0; i < 13; ++i) {
        if (nom == noms[i]) {
            etape = static_cast<magic::Etape>(i);
            return true;
        }
    }
    return false;
}

static bool entier(const std::string& texte, int& valeur) {
    std::istringstream flux(texte);
    char reste;
    return (flux >> valeur) && !(flux >> reste);
}

class Scenario {
public:
    void executer(const std::string& fichier);

private:
    void carte(const std::string& definition);
    void commencer();
    magic::ObjetId trouver(const std::string& nom, int joueur, magic::Zone horsDe = magic::Zone::Nombre) const;
    bool lireCible(const std::string& mot, int joueur, magic::Cible& cible) const;
    void placer(const std::vector<std::string>& m);
    void action(int joueur, const std::vector<std::string>& m, const std::string& attendu);
    void verifierEtat(const std::vector<std::string>& m);
    magic::Resultat jouer(int joueur, const magic::Action& action);

    std::vector<magic::Carte> cartes_;
    std::unique_ptr<magic::Partie> partie_;
};

void Scenario::carte(const std::string& definition) {
    const std::vector<std::string> champs = separer(definition, '|');
    if (champs.size() < 6) {
        echec("carte NOM | TYPE | COUT | TEXTE | FORCE | ENDURANCE [| MOTS-CLES]");
        return;
    }
    magic::Carte carte;
    carte.nom = champs[0];
    carte.ligneType = champs[1];
    carte.coutMana = champs[2];
    carte.texteOracle = champs[3];
    for (size_t i = 0; i + 1 < carte.texteOracle.size(); ++i) {
        if (carte.texteOracle[i] == '\\' && carte.texteOracle[i + 1] == 'n') carte.texteOracle.replace(i, 2, "\n");  // « \n » = saut de ligne
    }
    carte.force = champs[4];
    carte.endurance = champs[5];
    if (champs.size() > 6) {
        for (const std::string& mot : separer(champs[6], ',')) {
            if (!mot.empty()) carte.motsCles.push_back(mot);
        }
    }
    if (champs.size() > 7) carte.loyaute = champs[7];
    cartes_.push_back(carte);
}

void Scenario::commencer() {
    if (partie_) return;
    std::vector<magic::Deck> decks(2);
    decks[0].joueur = "Alice";
    decks[1].joueur = "Bob";
    for (magic::Deck& deck : decks) {
        deck.cartes = cartes_;
        for (int i = 0; i < 30; ++i) {
            magic::Carte remplissage;
            remplissage.nom = "Remplissage";
            remplissage.ligneType = "Instant";
            deck.cartes.push_back(remplissage);
        }
    }
    partie_ = std::make_unique<magic::Partie>(decks, 1);
}

magic::ObjetId Scenario::trouver(const std::string& nom, int joueur, magic::Zone horsDe) const {
    magic::ObjetId repli = magic::kAucunObjet;
    for (const magic::Objet& objet : partie_->etat().objets) {
        if (objet.proprietaire != joueur || objet.carte->nom != nom) continue;
        if (repli == magic::kAucunObjet) repli = objet.id;
        if (objet.zone != horsDe) return objet.id;
    }
    return repli;
}

// « Loup » (carte du même joueur que l'acteur), « loup@bob », « j1 » / « j2 » (joueurs)
bool Scenario::lireCible(const std::string& mot, int joueur, magic::Cible& cible) const {
    if (mot == "j1" || mot == "j2") {
        cible = magic::Cible::deJoueur(mot == "j1" ? 0 : 1);
        return true;
    }
    std::string nom = mot;
    int proprietaire = joueur;
    const std::vector<std::string> morceaux = separer(mot, '@');
    if (morceaux.size() == 2) {
        nom = morceaux[0];
        proprietaire = joueurNomme(morceaux[1]);
    }
    const magic::ObjetId id = proprietaire < 0 ? magic::kAucunObjet : trouver(nom, proprietaire);
    if (id == magic::kAucunObjet) return false;
    cible = magic::Cible::deObjet(id);
    return true;
}

void Scenario::placer(const std::vector<std::string>& m) {
    magic::Zone zone = magic::Zone::Nombre;
    if (m.size() != 4 || joueurNomme(m[1]) < 0 || !zoneNommee(m[3], zone)) {
        echec("place JOUEUR CARTE ZONE");
        return;
    }
    const magic::ObjetId id = trouver(m[2], joueurNomme(m[1]), zone);
    if (id == magic::kAucunObjet) {
        echec("carte inconnue : " + m[2]);
        return;
    }
    partie_->modeBac(true);
    partie_->appliquer(joueurNomme(m[1]), magic::Action::deplacer(id, zone));
    partie_->modeBac(false);
}

magic::Resultat Scenario::jouer(int joueur, const magic::Action& action) {
    const magic::Resultat resultat = partie_->appliquer(joueur, action);
    for (const magic::Evenement& e : resultat.evenements) ++reglesVues[e.regle];
    return resultat;
}

void Scenario::action(int joueur, const std::vector<std::string>& m, const std::string& attendu) {
    const std::string& verbe = m[1];
    magic::Action action = magic::Action::passerPriorite();

    if (verbe == "passer") {
        action = magic::Action::passerPriorite();
    } else if (verbe == "abandonner") {
        action = magic::Action::abandonner();
    } else if (verbe == "fin") {
        action = magic::Action::finDuTour();
    } else if (verbe == "vie" && m.size() == 4 && joueurNomme(m[2]) >= 0) {
        action = magic::Action::changerVie(joueurNomme(m[2]), std::stoi(m[3]));
    } else if (verbe == "garder") {
        action = magic::Action::garderMain();
    } else if (verbe == "mulligan") {
        action = magic::Action::mulligan();
    } else if (verbe == "choisir") {
        std::vector<int> ids;
        for (size_t i = 2; i < m.size(); ++i) {
            int valeur = 0;
            if (m[i].substr(0, 1) == "@") {
                valeur = trouver(m[i].substr(1), joueur);  // @Carte : la première carte de ce nom
            } else if (!entier(m[i], valeur)) {
                echec("choisir : des nombres ou @Carte attendus");
                return;
            }
            ids.push_back(valeur);
        }
        action = magic::Action::choisir(ids);
    } else if (m.size() >= 3 && (verbe == "terrain" || verbe == "mana" || verbe == "lancer" || verbe == "activer" || verbe == "piloter" || verbe == "repartir" || verbe == "empiler")) {
        const magic::ObjetId objet = trouver(m[2], joueur);
        if (objet == magic::kAucunObjet) {
            echec("carte inconnue : " + m[2]);
            return;
        }
        if (verbe == "terrain") action = magic::Action::jouerTerrain(objet);
        if (verbe == "empiler") action = magic::Action::empiler(objet);
        if (verbe == "mana") {
            magic::Mana couleur = magic::Mana::Nombre;
            if (m.size() > 3) magic::manaDepuisSymbole(m[3], couleur);
            action = magic::Action::activerCapaciteMana(objet, couleur, m.size() > 4 ? std::stoi(m[4]) : 0);
        }
        if (verbe == "lancer" || verbe == "activer") {
            action = verbe == "lancer" ? magic::Action::lancerSort(objet) : magic::Action::activerCapacite(objet, m.size() > 3 ? std::stoi(m[3]) : 0);
            for (size_t i = verbe == "lancer" ? 3 : 4; i < m.size(); ++i) {
                int valeur = 0;
                if (m[i].substr(0, 2) == "x=" && entier(m[i].substr(2), valeur)) {
                    action.x = valeur;
                } else if (m[i].substr(0, 5) == "mode=" && entier(m[i].substr(5), valeur)) {
                    action.mode = valeur;
                } else {
                    magic::Cible cible;
                    if (!lireCible(m[i], joueur, cible)) {
                        echec("cible inconnue : " + m[i]);
                        return;
                    }
                    action.cibles.push_back(cible);
                }
            }
        }
        if (verbe == "piloter" || verbe == "repartir") {
            std::vector<int> valeurs;
            for (size_t i = 3; i < m.size(); ++i) {
                int valeur = 0;
                if (verbe == "repartir" && entier(m[i], valeur)) {
                    valeurs.push_back(valeur);
                } else {
                    const magic::ObjetId creature = trouver(m[i], joueur);
                    if (creature == magic::kAucunObjet) {
                        echec("carte inconnue : " + m[i]);
                        return;
                    }
                    valeurs.push_back(creature);
                }
            }
            action = verbe == "piloter" ? magic::Action::piloter(objet, valeurs) : magic::Action::repartirDegats(objet, valeurs);
        }
    } else if (verbe == "attaquer" || verbe == "bloquer") {
        std::vector<magic::Lien> liens;
        for (size_t i = 2; i < m.size(); ++i) {
            magic::Lien lien;
            if (verbe == "attaquer") {
                lien.de = trouver(m[i], joueur);
                lien.vers = magic::Cible::deJoueur(1 - joueur);
            } else {
                const std::vector<std::string> paire = separer(m[i], ':');
                magic::Cible attaquant;
                if (paire.size() != 2 || !lireCible(paire[1], 1 - joueur, attaquant)) {
                    echec("bloquer BLOQUEUR:ATTAQUANT");
                    return;
                }
                lien.de = trouver(paire[0], joueur);
                lien.vers = attaquant;
            }
            liens.push_back(lien);
        }
        action = verbe == "attaquer" ? magic::Action::declarerAttaquants(liens) : magic::Action::declarerBloqueurs(liens);
    } else {
        echec("action inconnue : " + verbe);
        return;
    }

    const magic::Resultat resultat = jouer(joueur, action);
    if (attendu.empty() || attendu == "accepte") {
        if (!resultat.accepte) echec("action refusée alors qu'elle devait passer : " + resultat.regle + " (" + resultat.refus + ")");
    } else if (attendu.substr(0, 6) == "refus ") {
        const std::string regle = rogner(attendu.substr(6));
        if (resultat.accepte) echec("action acceptée alors que la règle " + regle + " devait la refuser");
        else if (resultat.regle != regle) echec("refus par " + resultat.regle + " au lieu de " + regle);
        ++reglesVues[resultat.regle];
    } else {
        echec("attendu inconnu : " + attendu);
    }
}

void Scenario::verifierEtat(const std::vector<std::string>& m) {
    int valeur = 0;
    const int taille = m.size();
    if (taille >= 3 && m[taille - 2] == "=" && entier(m[taille - 1], valeur)) {
        if ((m[1] == "vie" || m[1] == "energie") && taille == 5 && joueurNomme(m[2]) >= 0) {
            const magic::Joueur& joueur = partie_->etat().joueurs[joueurNomme(m[2])];
            const int reel = m[1] == "vie" ? joueur.vie : joueur.energie;
            if (reel != valeur) echec(m[1] + " de " + m[2] + " : " + std::to_string(reel) + " au lieu de " + std::to_string(valeur));
            return;
        }
        if (m[1] == "pile" && taille == 4) {
            if (static_cast<int>(partie_->etat().pile.size()) != valeur) echec("pile : " + std::to_string(partie_->etat().pile.size()) + " éléments au lieu de " + std::to_string(valeur));
            return;
        }
        if ((m[1] == "force" || m[1] == "endurance") && taille == 6) {
            const magic::ObjetId id = trouver(m[2], joueurNomme(m[3]));
            const int reel = id == magic::kAucunObjet ? -999 : (m[1] == "force" ? force_courante(partie_->etat(), id) : endurance_courante(partie_->etat(), id));
            if (reel != valeur) echec(m[1] + " de " + m[2] + " : " + std::to_string(reel) + " au lieu de " + std::to_string(valeur));
            return;
        }
        if (m[1] == "compteur" && taille == 7) {
            const magic::ObjetId id = trouver(m[2], joueurNomme(m[3]));
            const std::map<std::string, int>& compteurs = partie_->etat().objets[id].compteurs;
            const int reel = compteurs.count(m[4]) == 0 ? 0 : compteurs.at(m[4]);
            if (reel != valeur) echec("compteur " + m[4] + " de " + m[2] + " : " + std::to_string(reel) + " au lieu de " + std::to_string(valeur));
            return;
        }
    }
    if (m[1] == "zone" && taille == 6 && m[4] == "=") {
        magic::Zone zone = magic::Zone::Nombre;
        const magic::ObjetId id = trouver(m[2], joueurNomme(m[3]));
        if (!zoneNommee(m[5], zone) || id == magic::kAucunObjet) {
            echec("zone ou carte inconnue");
            return;
        }
        if (partie_->etat().objets[id].zone != zone) echec(m[2] + " n'est pas dans la zone " + m[5]);
        return;
    }
    if (m[1] == "engage" && taille == 6 && m[4] == "=") {
        const magic::ObjetId id = trouver(m[2], joueurNomme(m[3]));
        if (id == magic::kAucunObjet || partie_->etat().objets[id].engage != (m[5] == "oui")) echec(m[2] + " : engagement inattendu");
        return;
    }
    if (m[1] == "etape" && taille == 4 && m[2] == "=") {
        magic::Etape etape = magic::Etape::Degagement;
        if (!etapeNommee(m[3], etape) || partie_->etat().etape != etape) echec("étape inattendue : " + std::string(magic::nomEtape(partie_->etat().etape)));
        return;
    }
    if (m[1] == "evenement" && taille == 3) {
        for (const magic::Evenement& e : partie_->journal()) {
            if (e.regle == m[2]) return;
        }
        echec("aucun événement " + m[2] + " dans le journal");
        return;
    }
    if (m[1] == "gagnant" && taille == 4 && m[2] == "=") {
        const int attendu = m[3] == "personne" ? -1 : joueurNomme(m[3]);
        if (!partie_->etat().partieTerminee || partie_->etat().vainqueur != attendu) echec("fin de partie inattendue");
        return;
    }
    if (m[1] == "texte" && taille >= 3) {
        const std::string voulu = rogner(m[2]);
        for (const magic::Evenement& e : partie_->journal()) {
            if (e.texte.find(voulu) != std::string::npos) return;  // npos = introuvable
        }
        echec("aucune phrase du journal ne contient : " + voulu);
        return;
    }
    echec("verifier : forme inconnue");
}

void Scenario::executer(const std::string& fichier) {
    fichierCourant = fichier;
    ligneCourante = 0;
    std::ifstream flux(fichier);
    if (!flux) {
        verifier(false, "scénario illisible : " + fichier);
        return;
    }

    std::string ligne;
    while (std::getline(flux, ligne)) {
        ++ligneCourante;
        ligne = rogner(ligne);
        if (ligne.empty() || ligne[0] == '#' || ligne.substr(0, 6) == "titre ") continue;

        if (ligne.substr(0, 6) == "carte ") {
            carte(ligne.substr(6));
            continue;
        }
        commencer();

        std::string attendu;
        // « action => accepte | refus règle » : le « => » sépare l'attendu
        const size_t fleche = ligne.find(" => ");  // npos = pas de flèche
        if (fleche != std::string::npos) {
            attendu = rogner(ligne.substr(fleche + 4));
            ligne = rogner(ligne.substr(0, fleche));
        }

        const std::vector<std::string> m = mots(ligne);
        if (m[0] == "place") placer(m);
        else if (m[0] == "aller" && m.size() == 2) {
            magic::Etape etape = magic::Etape::Degagement;
            if (!etapeNommee(m[1], etape)) echec("étape inconnue : " + m[1]);
            else allerEn(*partie_, etape);
        } else if (m[0] == "avancer") {
            avancerEtape(*partie_);
        } else if (m[0] == "bac") {
            partie_->modeBac(m.size() > 1 && m[1] == "oui");
        } else if (m[0] == "verifier" && m.size() >= 2) verifierEtat(m);
        else if (m.size() >= 2 && joueurNomme(m[0]) >= 0) action(joueurNomme(m[0]), m, attendu);
        else echec("ligne incomprise : " + ligne);
    }
    partie_.reset();
    cartes_.clear();
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Usage : test_scenarios fichier.scn ..." << std::endl;
        return 2;
    }
    for (int i = 1; i < argc; ++i) {
        Scenario scenario;
        scenario.executer(argv[i]);
    }

    const std::vector<std::string> regles = magic::ArbitreBasique::regles();
    std::string sansScenario;
    int couvertes = 0;
    for (const std::string& regle : regles) {
        if (reglesVues.count(regle) > 0) ++couvertes;
        else sansScenario += (sansScenario.empty() ? "" : ", ") + regle;
    }
    std::cout << "Scénarios lus : " << argc - 1 << " ; règles de l'arbitre de base vues : " << couvertes << "/" << regles.size() << std::endl;
    if (!sansScenario.empty()) std::cout << "  pas encore dans un scénario : " << sansScenario << std::endl;
    return resumer();
}
