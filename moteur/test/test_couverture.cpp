#include <fstream>
#include <iostream>
#include <map>

#include "cartes/Chargement.hpp"
#include "test/Test.hpp"

static const std::string base = "data/database.sqlite";
static const std::string rapport = "moteur/cartes_non_gerees.md";

// rang du groupe = rang dans fichiers ; terrain d'abord, puis nombre de couleurs
static const char* requeteDuSet =
    "SELECT id, CAST(numero_collection AS INTEGER),"
    " CASE WHEN ligne_type LIKE '%Land%' THEN 7 WHEN couleurs = '[]' THEN 6 WHEN couleurs LIKE '%,%' THEN 5"
    " WHEN couleurs = '[\"W\"]' THEN 0 WHEN couleurs = '[\"U\"]' THEN 1 WHEN couleurs = '[\"B\"]' THEN 2"
    " WHEN couleurs = '[\"R\"]' THEN 3 ELSE 4 END"
    " FROM Cartes WHERE code_set = 'kld' AND langue = 'en' AND CAST(numero_collection AS INTEGER) <= 264"
    " ORDER BY CAST(numero_collection AS INTEGER)";

static const char* fichiers[] = {
    "80_cartes_blanches.chrpp — blanches",       "81_cartes_bleues.chrpp — bleues",
    "82_cartes_noires.chrpp — noires",           "83_cartes_rouges.chrpp — rouges",
    "84_cartes_vertes.chrpp — vertes",           "85_cartes_multicolores.chrpp — multicolores",
    "86_cartes_artefacts.chrpp — artefacts incolores", "87_cartes_terrains.chrpp — terrains",
};
const int nombre_de_groupes = 8;

// cartes de Kaladesh (1 à 264), en anglais : texte oracle ; groupes : numéro -> rang dans fichiers
static std::vector<LigneDeDeck> cartesDuSet(std::map<int, int>& groupes) {
    sqlite3* connexion = nullptr;
    sqlite3_stmt* requete = nullptr;
    std::vector<LigneDeDeck> lignes;
    sqlite3_open_v2(base.c_str(), &connexion, SQLITE_OPEN_READONLY, nullptr);
    sqlite3_prepare_v2(connexion, requeteDuSet, -1, &requete, nullptr);
    while (sqlite3_step(requete) == SQLITE_ROW) {
        lignes.push_back(LigneDeDeck{colonne(requete, 0), 1});
        groupes[sqlite3_column_int(requete, 1)] = sqlite3_column_int(requete, 2);
    }
    sqlite3_finalize(requete);
    sqlite3_close(connexion);
    return lignes;
}

static void ecrireCarte(std::ofstream& sortie, const Carte& carte) {
    sortie << "- " << carte.numero << " " << carte.nom << "\n";
    for (const std::string& ligne : carte.lignesNonLues) {
        sortie << "    - " << ligne << "\n";
    }
}

// n'échoue pas avant l'étape Fin : écrit ce qui reste dans rapport
int main() {
    std::map<int, int> groupes;
    std::vector<std::shared_ptr<const Carte>> cartes = lireCartes(base, cartesDuSet(groupes));
    verifier(cartes.size() == 264, "264 cartes dans le set");
    std::ofstream sortie(rapport);
    verifier(sortie.good(), "rapport ouvert en écriture");
    sortie << "# Cartes non gérées\n\nÉcrit par test_couverture : ne pas modifier à la main.\n";
    int nonGerees = 0;
    for (int groupe = 0; groupe < nombre_de_groupes; groupe++) {
        std::vector<std::shared_ptr<const Carte>> restantes;
        for (const std::shared_ptr<const Carte>& carte : cartes) {
            if (groupes[carte->numero] == groupe && !carte->lignesNonLues.empty()) {
                restantes.push_back(carte);
            }
        }
        sortie << "\n## " << fichiers[groupe] << " (" << restantes.size() << ")\n\n";
        for (const std::shared_ptr<const Carte>& carte : restantes) {
            ecrireCarte(sortie, *carte);
        }
        nonGerees += restantes.size();
    }
    sortie << "\ncartes gérées : " << cartes.size() - nonGerees << " / " << cartes.size() << "\n";
    std::cout << "cartes gérées : " << cartes.size() - nonGerees << " / " << cartes.size() << " ; détail dans " << rapport << "\n";
    return 0;
}
