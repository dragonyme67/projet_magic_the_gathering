#pragma once

#include <string>
#include <vector>

namespace magic {

// Données imprimées, immuables. *Imprime(e) = français, le reste = anglais (oracle)
struct Carte {
    std::string id;  // colonne id de la table Cartes
    std::string nom;
    std::string ligneType;

    std::string oracleId;
    std::string nomImprime;
    std::string ligneTypeImprimee;
    std::string coutMana;
    std::string texteOracle;
    std::string texteImprime;
    std::string force;  // texte ("*" possible)
    std::string endurance;
    std::string image;  // image_png

    bool estTerrain() const { return ligneType.find("Land") != std::string::npos; }
    bool estCreature() const { return ligneType.find("Creature") != std::string::npos; }

    const std::string& nomAffiche() const { return nomImprime.empty() ? nom : nomImprime; }
    const std::string& typeAffiche() const { return ligneTypeImprimee.empty() ? ligneType : ligneTypeImprimee; }
    const std::string& texteAffiche() const { return texteImprime.empty() ? texteOracle : texteImprime; }
};

struct Deck {
    std::string joueur;
    std::vector<Carte> cartes; 
};
}
