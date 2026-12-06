#pragma once

#include <string>
#include <vector>

namespace magic {

enum class Mana { Blanc, Bleu, Noir, Rouge, Vert, Incolore, Nombre };
constexpr int kNbMana = static_cast<int>(Mana::Nombre);
// "W", "U", "B", "R", "G", "C"
const char* symboleMana(Mana mana);
// false si le symbole est inconnu
bool manaDepuisSymbole(const std::string& symbole, Mana& mana);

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
    std::string loyaute;  // planeswalker
    std::string codeSet;  // « kld »
    std::string image;  // image_png
    std::vector<std::string> motsCles;  // colonne mots_cles (Flying…)

    bool estTerrain() const { return ligneType.find("Land") != std::string::npos; }
    // couleurs que produit « {T}: Add ... » (vide si la carte n'en produit pas)
    std::vector<Mana> manaProductible() const;
    // ni éphémère ni rituel
    bool estPermanent() const { return ligneType.find("Instant") == std::string::npos && ligneType.find("Sorcery") == std::string::npos; }
    bool estCreature() const { return ligneType.find("Creature") != std::string::npos; }

    // dans mots_cles, ou seul sur une ligne du texte oracle (« Flying », « Flying, vigilance »)
    bool aMotCle(const std::string& mot) const;
    // « Crew 2 » → 2, « Equip {3} » → 3 ; -1 si le mot n'est pas suivi d'un nombre
    int valeurMotCle(const std::string& mot) const;

    const std::string& nomAffiche() const { return nomImprime.empty() ? nom : nomImprime; }
    const std::string& typeAffiche() const { return ligneTypeImprimee.empty() ? ligneType : ligneTypeImprimee; }
    const std::string& texteAffiche() const { return texteImprime.empty() ? texteOracle : texteImprime; }
};

struct Deck {
    std::string joueur;
    std::vector<Carte> cartes; 
};
}
