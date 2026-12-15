#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <regex>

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

static void reglesAvantEtApresEvenement() {
    Partie partie(avecTerrains());
    verifier(partie.tracesAvant(0).empty(), "aucune trace avant premier coup");
    verifier(partie.appliquer(0, JouerTerrain(premierTerrain)).accepte, "terrain joué");
    const std::vector<LigneDeTrace> avant = partie.tracesAvant(0);
    const std::vector<LigneDeTrace> apres = partie.tracesAvant(1);
    const std::string terrain = std::to_string(premierTerrain);
    verifier(avant[0].genre == trace_coup, "début de coup noté");
    verifier(contient(avant, trace_regle, "terrain_valide", "demande_jouer_terrain(0, " + terrain + ")"), "terrain_valide avant événement");
    verifier(contient(avant, trace_regle, "terrain_joue", ""), "règle qui ajoute événement : avant lui");
    verifier(contient(apres, trace_fait_ajoute, "", "objet(" + terrain + ", 0, " + std::to_string(zone_champ_de_bataille) + ")"),
             "arrivée en jeu après événement");
    verifier(!contient(avant, trace_regle, "relire_tour", "") && !contient(apres, trace_regle, "relire_tour", ""), "relecture pas tracée");
}

static void refusGardeSesRegles() {
    Partie partie(avecTerrains());
    partie.appliquer(0, JouerTerrain(premierTerrain));
    const int refus = partie.journal().evenements.size();
    verifier(!partie.appliquer(0, JouerTerrain(secondTerrain)).accepte, "second terrain refusé");
    verifier(partie.journal().evenements[refus].code == evenement_refus, "refus au journal");
    verifier(contient(partie.tracesAvant(refus), trace_regle, "terrain_deja_joue", ""), "règle du refus avant son événement");
    verifier(partie.tracesAvant(refus + 1).empty(), "rien après refus");
}

static void essayerNeTracePas() {
    Partie partie(avecTerrains());
    verifier(partie.essayer(0, JouerTerrain(premierTerrain)).accepte, "essai accepté");
    verifier(partie.tracesAvant(0).empty(), "essai pas tracé");
}

static void copieIndependante() {
    Partie partie(avecTerrains());
    Partie copie = partie;
    copie.appliquer(0, JouerTerrain(premierTerrain));
    verifier(partie.tracesAvant(0).empty() && !copie.tracesAvant(0).empty(), "copie trace pour elle seule");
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
    reglesAvantEtApresEvenement();
    refusGardeSesRegles();
    essayerNeTracePas();
    copieIndependante();
    faitsEnClair();
    tableConformeAuxRegles();
    return 0;
}
