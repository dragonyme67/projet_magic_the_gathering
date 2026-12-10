#pragma once

#include <string>
#include <vector>

#include "magic/Game.hpp"

// Jeu en console : deux joueurs au même clavier, commandes appliquées au joueur attendu
class Console {
public:
    explicit Console(magic::Game& jeu);

    void run();

private:
    // faux = quitter
    bool traiter(const std::string& commande, const std::vector<std::string>& args);

    void jouer(const std::vector<std::string>& args);
    void deplacer(const std::vector<std::string>& args);
    void engager(const std::vector<std::string>& args, bool engage);
    void lancer(const std::vector<std::string>& args);
    void attaquer(const std::vector<std::string>& args);
    void bloquer(const std::vector<std::string>& args);
    void repartir(const std::vector<std::string>& args);
    void piloter(const std::vector<std::string>& args);
    void activer(const std::vector<std::string>& args);
    void capacites(const std::vector<std::string>& args);
    void cibles(const std::vector<std::string>& args);
    void choisir(const std::vector<std::string>& args);
    void surveiller(const std::vector<std::string>& args);
    void empiler(const std::vector<std::string>& args);
    void mana(const std::vector<std::string>& args);
    void jusqua(const std::vector<std::string>& args);
    void bac();
    void sauvegarde();
    void vie(const std::vector<std::string>& args);
    void carte(const std::vector<std::string>& args);
    void voir(const std::vector<std::string>& args);
    void journal(const std::vector<std::string>& args);
    void expliquer(const std::vector<std::string>& args);

    void appliquer(const magic::Action& action);

    // affiche l'usage s'il manque des arguments
    bool argumentsSuffisants(const std::vector<std::string>& args, int minimum, const char* usage) const;
    // affiche l'erreur si l'id est invalide
    bool lireObjet(const std::string& texte, magic::ObjetId& id) const;

    magic::Game& jeu_;
};
