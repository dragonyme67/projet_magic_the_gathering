#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "magic/Carte.hpp"
#include "magic/Operation.hpp"
#include "magic/Etat.hpp"

namespace magic {

// Effet écrit à la main pour une carte (provisoire : l'arbitre CHR les remplacera)
class ScriptCarte {
public:
    virtual ~ScriptCarte() {}

    // résolution d'un sort (element.capacite == -1) ou d'une capacité de la carte
    virtual void resoudre(const Etat& etat, const ElementPile& element, Operation& operation) = 0;
    // capacités statiques : s'installent quand la carte arrive sur le champ de bataille
    virtual void entreEnJeu(const Etat&, ObjetId, Operation&) {}
};

// Une carte sans script reste jouable : un permanent normal ; un sort ou une capacité
// sans effet connu se résout à vide, et l'explication le dit (effet_non_implemente)
class Registre {
public:
    // par nom de carte (anglais)
    static void enregistrer(const std::string& nom, std::shared_ptr<ScriptCarte> script);
    static void vider();
    // script vide si la carte n'en a pas
    static std::shared_ptr<ScriptCarte> trouver(const Carte& carte);
    static std::vector<std::string> noms();
};

// Effets simples lus dans le texte (« you get {E}{E} », « you gain 3 life », « draw a card », « scry 2 »).
// Renvoie faux si une phrase n'est pas comprise : ce qui l'était a été fait quand même.
bool effetGenerique(const std::string& effet, JoueurId controleur, ObjetId source, Operation& operation);

// Le même texte est-il compris, sans rien faire ?
bool effetCompris(const std::string& effet);

// « Enchanted creature gets +2/+2 and has flying », « Equipped creature gets +1/+1 » :
// installe les effets qui suivent l'objet auquel la carte est attachée
void installerEffetsDAttachement(const Carte& carte, ObjetId objet, Operation& operation);

}
