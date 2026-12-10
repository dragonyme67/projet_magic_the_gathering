# Moteur de jeu (`magic_core`)

Bibliothèque C++ sans Drogon ni SQLite : l'état d'une partie, les actions des joueurs et un arbitre qui dit si une action est permise et ce qui s'ensuit. Le backend (`../backend`) et la console (`console/`) l'appellent.

```bash
cmake -S moteur -B moteur/build && cmake --build moteur/build -j
ctest --test-dir moteur/build --output-on-failure    # tous les tests, dont les scénarios et le rapport
./moteur/build/console_moteur [graine] [--complet]   # jouer en console (« aide » liste les commandes)
./moteur/build/rapport_cartes [--liste]              # quelles cartes de Kaladesh sont gérées (depuis la racine du projet)
```

## Qui fait quoi

| Pièce | Rôle |
|---|---|
| `Etat` | tout ce qui décrit la partie : joueurs, zones, objets, pile, combat, choix en attente… |
| `Action` | ce qu'un joueur demande (jouer un terrain, lancer un sort, passer la priorité…) |
| `Executeur` + `Operation` | la partie **mécanique** : déplacer une carte, payer, empiler. Aucune règle (`if` de règle) ici. Chaque primitive `Operation` écrit un `Evenement` |
| `Arbitre` (`ArbitreBasique`) | les **règles** : `valider` (refus nommé), `reagir` (déclencheurs, lien de vie, dégâts de combat…), `verifierEtat` (actions basées sur l'état), `resoudre` (effet d'un sort ou d'une capacité), `remplacerZone` |
| `Partie` | la boucle d'une action : valider, exécuter, puis réagir et vérifier l'état jusqu'à ce que plus rien ne change, déclencheurs mis sur la pile |
| `Explicateur` + `Libelles.cpp` | transforme chaque événement en phrase (un gabarit par règle) et remonte la chaîne de causes |
| `Registre` + `ScriptCarte` | un effet écrit à la main pour une carte ; sans script, une carte reste jouable |
| `Game` | le point d'entrée (console, backend) : une partie, sauvegarde et rejeu, `avancerJusqua` |

`ArbitreBasique` est provisoire : l'arbitre CHR++ (étape 17 de `docs/feuille_de_route.md`) le remplacera derrière la même interface `Arbitre`. C'est pourquoi chaque règle y est **nommée** et écrite dans un seul fichier (`src/ArbitreBasique.cpp`).

## Ajouter une règle de refus (`valider`)

1. Dans `src/ArbitreBasique.cpp` : ajouter le nom dans la liste `kRegles`, puis un test `if (...) return refuser("nom_de_la_regle");` au bon endroit de `valider` (ajouter `verdict.parametres["manque"] = …` si le texte a besoin d'un nombre).
2. Dans `src/Libelles.cpp` : ajouter `{"nom_de_la_regle", "Texte du refus. {manque} …", "numéro CR facultatif"}`.
   `{cle}` = un entier des paramètres ; `{cle:joueur}`, `{cle:objet}`, `{cle:zone}`, `{cle:phase}`, `{cle:etape}`, `{cle:mana}` = un nom lu dans l'état.
3. Un scénario dans `test/scenarios/` (voir `LISEZMOI.txt`) avec `=> refus nom_de_la_regle`.

Le test `explication` échoue si une règle de `kRegles`, une primitive de `Operation::regles()` ou une règle de `regles/Regles.chrpp` n'a pas de gabarit.

## Ajouter un événement

Une nouvelle primitive d'écriture va dans `Operation` (`src/Operation.cpp`) : elle change l'état puis appelle `noter("regle", {{"cle", valeur}})`. Ajouter son nom dans `Operation::regles()` et son gabarit dans `Libelles.cpp`. Une règle qui agit (comme le lien de vie) appelle cette primitive depuis `ArbitreBasique::reagir` ; l'événement porte alors `source = "arbitre"` et pour cause l'événement auquel la règle réagit.

## Ajouter une carte

Rien à faire pour qu'une carte soit **jouable** : permanents, mots-clés (vol, initiative…), capacités de mana, déclencheurs et effets simples lus dans le texte (`you get {E}`, `you gain N life`, `draw N cards`, `scry N`), Fabricate, Crew, Equip, auras, planeswalkers.
`rapport_cartes --liste` dit ce qui manque à chaque carte.

Pour écrire l'effet d'une carte à la main : une classe qui hérite de `ScriptCarte` (`include/magic/Script.hpp`) et `Registre::enregistrer("Nom anglais", std::make_shared<MaClasse>())`.
- `resoudre(etat, element, operation)` : l'effet du sort (`element.capacite == -1`) ou de la capacité numéro `element.capacite` (rang dans `lireCapacites`) ; il écrit par les primitives `operation`.
- `entreEnJeu(etat, objet, operation)` : une capacité statique s'installe ici (`operation.ajouterEffet`).
Voir `test/test_capacites.cpp` (`Gonfleur`, `Seigneur`, `Exileur`) pour des exemples.

## Ajouter un test

- Un scénario texte : `test/scenarios/*.scn` (faits de départ, actions, attendus ; `LISEZMOI.txt` décrit le format). Le test `scenarios` les lance tous et dit combien de règles de l'arbitre y apparaissent.
- Un test C++ : `test/test_<domaine>.cpp`, à ajouter à la liste du `foreach` de `CMakeLists.txt`. `Test.hpp` fournit `verifier`, `creerDecks`, `allerEn(partie, étape)` et `avancerEtape(partie)`.

## Limites connues

- Pas de couches (613) : un horodatage simple suffit pour le set.
- Un seul jeu de règles de remplacement (« au lieu d'aller au cimetière, exil »).
- Les coûts de capacité qui demandent un choix (sacrifice, défausse) ne sont pas gérés : la capacité est signalée « non gérée ».
- Les numéros de règles officielles (`cr`) sont indicatifs ; version des règles : voir `../README.md`.
