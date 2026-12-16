#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <regex>

#include "actions/DebutDePartie.hpp"
#include "actions/JouerTerrain.hpp"
#include "codes/Evenements.hpp"
#include "codes/GenresDeTrace.hpp"
#include "codes/Zones.hpp"
#include "partie/Partie.hpp"
#include "store/Enregistreur.hpp"
#include "test/Test.hpp"
#include "textes/TextesDesFaits.hpp"

static int premierTerrain = 0;
static int secondTerrain = 1;

static Etat avecTerrains() {
    Etat etat = etatDeDepart();
    premierTerrain = ajouterObjet(etat, fabriquerTerrain(), 0, zone_main);
    secondTerrain = ajouterObjet(etat, fabriquerTerrain(), 0, zone_main);
    return etat;
}

static bool contient(const std::vector<LigneDeTrace>& lignes, int genre, const std::string& regle, const std::string& faits) {
    for (const LigneDeTrace& ligne : lignes) {
        if (ligne.genre == genre && ligne.regle == regle && ligne.faits.find(faits) != std::string::npos) {
            return true;
        }
    }
    return false;
}

static void ligneDeRegleLue() {
    LigneDeTrace ligne;
    verifier(lireTrace("TRACE [COMMIT][a_engager][2][attaquant_s_engage]Commit rule with: a_engager#12(5, -1), engage#4(1)\n", ligne), "règle lue");
    verifier(ligne.genre == trace_regle && ligne.regle == "attaquant_s_engage", "nom de la règle");
    verifier(ligne.faits == "a_engager(5, -1), engage(1)", "faits sans numéros");
}

static void lignesDeFaitsLues() {
    LigneDeTrace ajout;
    LigneDeTrace retrait;
    LigneDeTrace autre;
    verifier(lireTrace("TRACE [INSERT][]      New constraint inserted: engage#7(3)\n", ajout), "ajout lu");
    verifier(ajout.genre == trace_fait_ajoute && ajout.regle.empty() && ajout.faits == "engage(3)", "fait ajouté");
    verifier(lireTrace("TRACE [REMOVE][a][1][r]Remove constraint: passes#10(1)\n", retrait), "retrait lu");
    verifier(retrait.genre == trace_fait_retire && retrait.regle.empty() && retrait.faits == "passes(1)", "fait retiré");
    verifier(!lireTrace("TRACE [TRY][a][1][r]Try occurrence 1", autre), "autre ligne ignorée");
}

static void reglesDeLEvenement() {
    Partie partie(avecTerrains());
    verifier(partie.tracesDe(0).empty(), "aucune trace avant premier coup");
    verifier(partie.appliquer(0, JouerTerrain(premierTerrain)).accepte, "terrain joué");
    verifier(partie.journal().evenements[0].code == evenement_terrain_joue, "terrain joué : événement 0");
    const std::vector<LigneDeTrace> traces = partie.tracesDe(0);
    const std::string terrain = std::to_string(premierTerrain);
    verifier(contient(traces, trace_fait_du_joueur, "", "demande_jouer_terrain(0, " + terrain + ")"), "demande du joueur");
    verifier(contient(traces, trace_regle, "terrain_valide", "demande_jouer_terrain(0, " + terrain + ")"), "règle qui mène à l'événement");
    verifier(contient(traces, trace_regle, "terrain_joue", ""), "règle qui ajoute l'événement");
    verifier(contient(traces, trace_fait_ajoute, "", "objet(" + terrain + ", 0, " + std::to_string(zone_champ_de_bataille) + ")"),
             "conséquence de l'événement, ajoutée après lui");
    verifier(!contient(traces, trace_regle, "relire_tour", ""), "relecture pas tracée");
}

// chaque pioche garde le déplacement de sa carte, et elle seule
static void piochesSeparees() {
    Etat etat = etatDeDepart();
    for (int i = 0; i < 20; i++) {
        etat.objets[ajouterObjet(etat, fabriquerTerrain(), i % 2, zone_bibliotheque)].position = i / 2;
    }
    Partie partie(etat);
    partie.appliquer(0, DebutDePartie());
    int pioches = 0;
    const std::vector<Evenement>& evenements = partie.journal().evenements;
    for (int numero = 0; numero < evenements.size(); numero++) {
        if (evenements[numero].code != evenement_pioche) {
            continue;
        }
        pioches++;
        const std::string joueur = std::to_string(evenements[numero].a);
        const std::string carte = std::to_string(evenements[numero].b);
        const std::string zone = std::to_string(zone_main);
        int cartesEnMain = 0;
        int reglesDePioche = 0;
        int finDePioche = 0;
        for (const LigneDeTrace& ligne : partie.tracesDe(numero)) {
            if (ligne.genre == trace_fait_ajoute && ligne.faits.rfind("objet(", 0) == 0) {
                cartesEnMain++;
                verifier(ligne.faits == "objet(" + carte + ", " + joueur + ", " + zone + ")", "la carte piochée par cet événement");
            }
            reglesDePioche += ligne.regle == "carte_piochee";
            finDePioche += ligne.regle == "main_de_depart_piochee";
        }
        verifier(cartesEnMain == 1 && reglesDePioche == 1, "une seule carte par pioche");
        verifier(finDePioche == (pioches % 7 == 0 ? 1 : 0), "main complète : avec la septième carte");
    }
    verifier(pioches == 14, "deux mains de sept cartes");
    // main_de_depart(J, N - 1, I) en fin de règle est une boucle dans le code généré
    verifier(evenements[15].code == evenement_etape, "dégagement après les pioches");
    verifier(contient(partie.tracesDe(15), trace_regle, "premier_tour", ""), "dégagement : sa règle");
    verifier(!contient(partie.tracesDe(15), trace_regle, "chercher_le_dessus", ""), "dégagement : aucune pioche");
}

static void refusGardeSesRegles() {
    Partie partie(avecTerrains());
    partie.appliquer(0, JouerTerrain(premierTerrain));
    const int refus = partie.journal().evenements.size();
    verifier(!partie.appliquer(0, JouerTerrain(secondTerrain)).accepte, "second terrain refusé");
    verifier(partie.journal().evenements[refus].code == evenement_refus, "refus au journal");
    verifier(contient(partie.tracesDe(refus), trace_regle, "terrain_deja_joue", ""), "règle du refus avec son événement");
    verifier(partie.tracesDe(refus + 1).empty(), "rien après refus");
}

static void essayerNeTracePas() {
    Partie partie(avecTerrains());
    verifier(partie.essayer(0, JouerTerrain(premierTerrain)).accepte, "essai accepté");
    verifier(partie.tracesDe(0).empty(), "essai pas tracé");
}

static void copieIndependante() {
    Partie partie(avecTerrains());
    Partie copie = partie;
    copie.appliquer(0, JouerTerrain(premierTerrain));
    verifier(partie.tracesDe(0).empty() && !copie.tracesDe(0).empty(), "copie trace pour elle seule");
}

static void faitsEnClair() {
    Etat etat = etatDeDepart();
    const int enMain = ajouterObjet(etat, fabriquerTerrain(), 1, zone_main);
    const int cachee = ajouterObjet(etat, fabriquerTerrain(), 1, zone_bibliotheque);
    const std::string n = std::to_string(enMain);
    const std::string nom = etat.objets[enMain].carte->nomAffiche + " #" + n;
    verifier(faitsLisibles(etat, "objet(" + n + ", 1, 1), etape(3)") == "objet(" + nom + ", Bob, main), etape(phase principale 1)", "chaque argument selon son sens");
    verifier(faitsLisibles(etat, "vie(0, 1)") == "vie(Alice, 1)", "un vrai nombre reste un nombre");
    verifier(faitsLisibles(etat, "piocher(0, 52), piocher(0, -1)") == "piocher(Alice, [52]), piocher(Alice, -1)", "événement du journal");
    verifier(faitsLisibles(etat, "cible_element(0, 0, 1, 1), cible_element(0, 1, 0, " + n + ")") ==
             "cible_element(0, 0, 1, Bob), cible_element(0, 1, 0, " + nom + ")", "cible joueur ou objet");
    verifier(faitsLisibles(etat, "dessus(1, " + std::to_string(cachee) + ", 0)") == "dessus(Bob, carte #" + std::to_string(cachee) + ", 0)",
             "carte de bibliothèque pas dévoilée");
    verifier(faitsLisibles(etat, "inconnue(1, 2), relire(), engage(9999)") == "inconnue(1, 2), relire(), engage(9999)", "sinon laissé en chiffres");
}

// la table doit suivre les déclarations des règles
static void tableConformeAuxRegles() {
    std::map<std::string, int> declarees;
    const std::regex declaration("(\\w+)\\(([^)]*)\\)");
    for (const auto& fichier : std::filesystem::directory_iterator("moteur/regles")) {
        std::ifstream flux(fichier.path());
        std::string ligne;
        while (std::getline(flux, ligne)) {
            if (ligne.rfind("<chr_constraint>", 0) != 0) {
                continue;
            }
            ligne = ligne.substr(0, ligne.find("//"));
            for (std::sregex_iterator i(ligne.begin(), ligne.end(), declaration), fin; i != fin; ++i) {
                const std::string arguments = (*i)[2];
                declarees[(*i)[1]] = std::count(arguments.begin(), arguments.end(), '+');
            }
        }
    }
    for (const auto& contrainte : argumentsDesContraintes()) {
        verifier(declarees.count(contrainte.first) == 1, contrainte.first + " déclarée dans les règles");
        verifier(declarees[contrainte.first] == contrainte.second.size(), contrainte.first + " : un sens par argument");
    }
}

int main() {
    ligneDeRegleLue();
    lignesDeFaitsLues();
    reglesDeLEvenement();
    piochesSeparees();
    refusGardeSesRegles();
    essayerNeTracePas();
    copieIndependante();
    faitsEnClair();
    tableConformeAuxRegles();
    return 0;
}
