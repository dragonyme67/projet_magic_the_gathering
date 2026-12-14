#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>

#include "cartes/Chargement.hpp"
#include "cartes/LectureCapacites.hpp"
#include "cartes/Traduction.hpp"
#include "editions/kaladesh/Cartes.hpp"
#include "editions/kaladesh/Kaladesh.hpp"
#include "test/Test.hpp"

static const std::string base = "data/database.sqlite";
static const std::string rapport = "moteur/editions/kaladesh/cartes_non_gerees.md";

static const char* requeteDuSet =
    "SELECT id, CAST(numero_collection AS INTEGER),"
    " CASE WHEN ligne_type LIKE '%Land%' THEN 7 WHEN couleurs = '[]' THEN 6 WHEN couleurs LIKE '%,%' THEN 5"
    " WHEN couleurs = '[\"W\"]' THEN 0 WHEN couleurs = '[\"U\"]' THEN 1 WHEN couleurs = '[\"B\"]' THEN 2"
    " WHEN couleurs = '[\"R\"]' THEN 3 ELSE 4 END, texte_oracle"
    " FROM Cartes WHERE code_set = ? AND langue = 'en' AND CAST(numero_collection AS INTEGER) <= ?"
    " ORDER BY CAST(numero_collection AS INTEGER)";

static const char* fichiers[] = {
    "80_cartes_blanches.chrpp — blanches",       "81_cartes_bleues.chrpp — bleues",
    "82_cartes_noires.chrpp — noires",           "83_cartes_rouges.chrpp — rouges",
    "84_cartes_vertes.chrpp — vertes",           "85_cartes_multicolores.chrpp — multicolores",
    "86_cartes_artefacts.chrpp — artefacts incolores", "87_cartes_terrains.chrpp — terrains",
};
const int nombre_de_groupes = 8;

static int lignesPorteuses(const std::string& texteOracle) {
    int nombre = 0;
    for (const std::string& ligne : lignes(texteOracle)) {
        if (!sansRappel(ligne).empty() && ligne.rfind("Choose one", 0) != 0) {
            nombre++;
        }
    }
    return nombre;
}

static std::vector<LigneDeDeck> cartesDuSet(std::map<int, int>& groupes, std::map<int, int>& porteuses) {
    sqlite3* connexion = nullptr;
    sqlite3_stmt* requete = nullptr;
    std::vector<LigneDeDeck> lignes;
    sqlite3_open_v2(base.c_str(), &connexion, SQLITE_OPEN_READONLY, nullptr);
    sqlite3_prepare_v2(connexion, requeteDuSet, -1, &requete, nullptr);
    sqlite3_bind_text(requete, 1, kaladesh_code, -1, SQLITE_STATIC);
    sqlite3_bind_int(requete, 2, kaladesh_nombre_de_cartes);
    while (sqlite3_step(requete) == SQLITE_ROW) {
        lignes.push_back(LigneDeDeck{colonne(requete, 0), 1});
        groupes[sqlite3_column_int(requete, 1)] = sqlite3_column_int(requete, 2);
        porteuses[sqlite3_column_int(requete, 1)] = lignesPorteuses(colonne(requete, 3));
    }
    sqlite3_finalize(requete);
    sqlite3_close(connexion);
    return lignes;
}

static void ecrireCarte(std::ofstream& sortie, const Carte& carte, int porteuses) {
    const bool partielle = carte.lignesNonLues.size() < porteuses;
    sortie << "- " << carte.numero << " " << carte.nom << (partielle ? " — partielle" : " — rien de lu") << "\n";
    for (const std::string& ligne : carte.lignesNonLues) {
        sortie << "    - " << ligne << "\n";
    }
}

// lignes non lues traitées par des règles propres (Cartes.hpp) : carte gérée
static bool reste(const Carte& carte) {
    const bool reglesPropres = std::find(cartes_a_regles_propres.begin(), cartes_a_regles_propres.end(), carte.numero) != cartes_a_regles_propres.end();
    return !carte.lignesNonLues.empty() && !reglesPropres;
}

int main() {
    std::map<int, int> groupes;
    std::map<int, int> porteuses;
    std::vector<std::shared_ptr<const Carte>> cartes = lireCartes(base, cartesDuSet(groupes, porteuses));
    verifier(cartes.size() == kaladesh_nombre_de_cartes, "toutes les cartes du set");
    std::ofstream sortie(rapport);
    verifier(sortie.good(), "rapport ouvert en écriture");
    sortie << "# Cartes non gérées\n\nÉcrit par test_couverture : ne pas modifier à la main.\n";
    int nonGerees = 0;
    for (int groupe = 0; groupe < nombre_de_groupes; groupe++) {
        std::vector<std::shared_ptr<const Carte>> restantes;
        for (const std::shared_ptr<const Carte>& carte : cartes) {
            if (groupes[carte->numero] == groupe && reste(*carte)) {
                restantes.push_back(carte);
            }
        }
        sortie << "\n## " << fichiers[groupe] << " (" << restantes.size() << ")\n\n";
        for (const std::shared_ptr<const Carte>& carte : restantes) {
            ecrireCarte(sortie, *carte, porteuses[carte->numero]);
        }
        nonGerees += restantes.size();
    }
    sortie << "\ncartes gérées : " << cartes.size() - nonGerees << " / " << cartes.size() << "\n";
    std::cout << "cartes gérées : " << cartes.size() - nonGerees << " / " << cartes.size() << " ; détail dans " << rapport << "\n";
    return 0;
}
