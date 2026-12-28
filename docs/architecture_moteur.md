# Architecture du nouveau moteur

Ce document dit **comment** le moteur décrit dans `modele_chr.md` sera écrit : les dossiers, les fichiers, les classes, les codes entiers, l'organisation des règles CHR++ et l'ordre de construction.

> Statut : **validé** (version 3, après les retours du 10 décembre). Le découpage en sessions de travail, avec le prompt de chacune, est dans `etapes_moteur.md`.
> Tous les exemples CHR++ de ce document ont été compilés avec `chrppc` 1.90 et exécutés, avec ces noms et en C++17. C'est le cas de l'exemple complet du Secoureur aérien (`modele_chr.md` §8), des règles réparties en plusieurs fichiers, de la relecture par `99_relire.chrpp` et de la classe `Action` qui ne montre pas le store au backend.

## Sommaire

1. [Le but et les principes](#1-le-but-et-les-principes)
2. [Les dossiers du projet](#2-les-dossiers-du-projet)
3. [Le moteur, dossier par dossier](#3-le-moteur-dossier-par-dossier)
4. [Je cherche… j'ouvre…](#4-je-cherche-jouvre)
5. [Les codes : des entiers aux noms lisibles](#5-les-codes--des-entiers-aux-noms-lisibles)
6. [Les classes C++](#6-les-classes-c)
7. [Le chemin d'une action](#7-le-chemin-dune-action)
8. [Le contrat entre l'Etat et le store](#8-le-contrat-entre-letat-et-le-store)
9. [Les règles CHR++](#9-les-règles-chr)
10. [Ce qu'on reprend de l'ancien moteur](#10-ce-quon-reprend-de-lancien-moteur)
11. [Le backend et le front](#11-le-backend-et-le-front)
12. [Ordre de construction](#12-ordre-de-construction)
13. [Décisions](#13-décisions)

---

## 1. Le but et les principes

**Le but** : un moteur **complet**, qui joue une vraie partie de Magic avec les 264 cartes de Kaladesh. Il gère le tour, la pile, le combat, les capacités, les choix, les mécaniques du set et les règles propres à chaque carte. Toutes les règles sont en CHR++, et chaque refus et chaque effet est expliqué au joueur.

**Les principes** :

1. **Le C++ garde la partie, CHR++ applique les règles** (`modele_chr.md`). Le C++ ne contient aucune règle du jeu : un `if` qui dit « on a le droit » ou « alors il se passe aussi » va en CHR++.
2. **Tout est entier, avec des noms lisibles.** L'état et les règles ne manipulent que des entiers : des identifiants (joueurs 0 et 1, objets) et des codes nommés `famille_nom` : `mot_cle_vol`, `type_creature`, `zone_main`, `etape_attaquants`, `refus_bloqueur_vol`. Un compteur +1/+1 est « +1 en force, +1 en endurance ». Le texte (« Flying », « +1/+1 », les phrases du journal) n'existe que pour l'interface, dans le dossier `textes/`.
3. **Une hiérarchie qu'on lit.** Un dossier par rôle, un fichier par classe ou par thème, et un nom de fichier qui dit ce qu'il contient. On préfère plus de fichiers courts à peu de fichiers longs : au-delà d'environ 200 lignes, un fichier est découpé par thème. On ne range jamais une fonction dans un fichier « parce qu'il était ouvert ».
4. **De l'héritage là où plusieurs classes ont la même forme** : chaque action du joueur est une classe fille d'`Action`, chaque genre de capacité une classe fille de `Capacite`. Ailleurs, des `struct` simples et de la composition (`Partie` contient un `Etat`, qui contient des `Joueur` et des `Objet`).
5. **Des fonctions simples** : une fonction fait une chose, et son nom dit laquelle.
6. **Peu de commentaires.** Un nom clair vaut mieux qu'un commentaire : on n'en écrit un que s'il apprend ce que le code ne dit pas. Il est alors factuel, court et sans articles (le, la, les, des…) : `// mots-clés lus dans données Scryfall`, et non `// codes/MotsCles.hpp — les mots-clés lus dans les données Scryfall (traduits par cartes/Traduction.cpp)`. Un commentaire ne répète ni le nom du fichier, ni le code, ni qui l'appelle. Seule exception : chaque fichier de règles commence par son nom (§9).
7. **Uniquement des notions C++ déjà connues** (§13).
8. **Chaque fait et chaque règle sont testés.** Le test d'aller-retour vérifie chaque fait de base, et chaque fichier de règles a son fichier de test.

---

## 2. Les dossiers du projet

```
Projet_Magic/
├── moteur/              le moteur (C++ + CHR++)
├── backend/             Drogon : routes HTTP, conversion JSON ⇄ moteur, sauvegarde
├── frontend/            React + TypeScript : l'affichage, aucune règle
├── data/                database.sqlite : les cartes de Kaladesh (lecture seule)
├── resources/           decks fournis (deck_1.json, deck_2.json) et exports Scryfall (kld.json, tkld.json) ; decks importés : data/decks/
├── utils/               import Scryfall → SQLite
└── docs/                modele_chr.md (le quoi), architecture_moteur.md (le comment), etapes_moteur.md (les prompts), tuto.md, composants_front.md
```

---

## 3. Le moteur, dossier par dossier

```
moteur/
├── CMakeLists.txt                    bibliothèque magic_core (C++17), tests, chrppc sur les règles recollées
├── README.md                         compiler, tester, où ajouter une règle, une carte, un test
│
├── codes/                            les entiers qui remplacent le texte : une famille par fichier
│   ├── Zones.hpp                     zone_bibliotheque, zone_main, zone_champ_de_bataille…
│   ├── Etapes.hpp                    etape_degagement … etape_nettoyage
│   ├── Types.hpp                     type_terrain, type_creature… et sous-types utiles (type_vehicule, type_aura…)
│   ├── MotsCles.hpp                  mot_cle_vol, mot_cle_portee…
│   ├── Couleurs.hpp                  couleur_blanc … couleur_incolore, nombre_de_couleurs
│   ├── Durees.hpp                    duree_fin_du_tour, duree_tant_que_source…
│   ├── Decisions.hpp                 decision_priorite, decision_attaquants… : ce que le jeu attend
│   ├── GenresDeTrace.hpp             trace_fait_du_joueur, trace_regle, trace_fait_ajoute, trace_fait_retire
│   ├── GenresDeChoix.hpp             choix_defausse, choix_surveillance, choix_oui_non, choix_mode…
│   ├── GenresDEffets.hpp             effet_piocher, effet_gagner_vie, effet_infliger_degats…
│   ├── Declencheurs.hpp              declencheur_arrive_en_jeu, declencheur_meurt, declencheur_attaque…
│   ├── Conditions.hpp, Quantites.hpp condition d'un effet, d'où vient sa quantité
│   ├── Couts.hpp, Criteres.hpp       coûts à choisir, conditions en plus sur un objet visé
│   ├── ReglesPermanentes.hpp         règles changées tant que la source est en jeu
│   ├── Retenus.hpp                   cartes retenues pendant une résolution
│   ├── Refus.hpp                     refus_aucun, refus_bloqueur_vol…
│   ├── ElementsDePile.hpp            element_sort : genre d'un élément de pile
│   └── Evenements.hpp                evenement_engage, evenement_degats_joueur…
│
├── cartes/                           ce qui est imprimé : lu une fois au chargement, jamais modifié
│   ├── Carte.hpp                     struct Carte : codes, capacités, textes d'affichage
│   ├── Deck.hpp                      struct Deck
│   ├── Cout.hpp/.cpp                 struct Cout et lireCout("{2}{R}")
│   ├── Effet.hpp                     ce que fait un sort ou une capacité : genre, quantité, cible exigée
│   ├── ExigenceDeCible.hpp           ce que doit être une cible (« target creature you control »)
│   ├── Capacite.hpp                  classe mère : virtual void projeter(int objet, int numero, REGLES& store) const
│   ├── CapaciteMana.hpp/.cpp         « {T}: Add {G}. »
│   ├── CapaciteActivee.hpp/.cpp      « {2}, {T}: … », Équipement, Équipage
│   ├── CapaciteDeclenchee.hpp/.cpp   « When… / Whenever… / At the beginning of… »
│   ├── CapaciteStatique.hpp/.cpp     « Other creatures you control get +1/+1 »
│   ├── CapaciteLoyaute.hpp/.cpp      « +1: … » d'un planeswalker
│   ├── Traduction.hpp/.cpp           texte Scryfall → codes : "Flying" → mot_cle_vol, "Creature" → type_creature
│   ├── LectureCapacites.hpp/.cpp     texte oracle → capacités : découpe des lignes, coût, déclencheur
│   ├── LectureEffets.hpp/.cpp        phrase d'effet → Effet : « draw two cards » → effet_piocher, 2
│   ├── LectureActions.cpp            phrases d'effet plus longues, avec Lecture.hpp (lecture en cours)
│   ├── LectureCouts.hpp/.cpp         coût d'activation, « sacrifice an artifact » → CoutAChoisir
│   ├── CoutAChoisir.hpp              coût payé avec des objets choisis
│   ├── LectureCibles.hpp/.cpp        « target … » → ExigenceDeCible
│   ├── Jetons.hpp/.cpp               les cartes de jetons (Servo, Thopter…), chargées au démarrage
│   └── Chargement.hpp/.cpp           data/database.sqlite + resources/deck_N.json → Deck
│
├── etat/                             la partie entre deux décisions : des données, aucune règle
│   ├── Etat.hpp/.cpp                 l'état complet ; dans(joueur, zone) pour l'affichage
│   ├── Joueur.hpp
│   ├── Objet.hpp                     Objet et Compteur
│   ├── Cible.hpp                     un joueur ou un objet
│   ├── ElementPile.hpp               un sort ou une capacité sur la pile
│   ├── Combat.hpp                    une attaque : attaquant, ce qu'il attaque, bloqueurs, répartition
│   ├── EffetContinu.hpp              « +2/+2 jusqu'à la fin du tour », mot-clé donné, devient une créature
│   ├── DeclencheurEnAttente.hpp      déclencheur pas encore sur la pile
│   └── ChoixEnAttente.hpp            la question posée à un joueur, et ses options
│
├── actions/                          ce qu'un joueur demande : une classe fille par action
│   ├── Action.hpp                    classe mère : virtual void demander(int joueur, REGLES& store) const
│   ├── Lien.hpp                      attaquant → ce qu'il attaque, ou bloqueur → attaquant
│   ├── JouerTerrain.hpp/.cpp
│   ├── LancerSort.hpp/.cpp           objet, X, mode, cibles
│   ├── ActiverCapacite.hpp/.cpp      objet, numéro de capacité, X, cibles
│   ├── ActiverMana.hpp/.cpp          objet, couleur choisie
│   ├── Piloter.hpp/.cpp              véhicule, créatures de l'équipage
│   ├── PasserPriorite.hpp/.cpp
│   ├── DeclarerAttaquants.hpp/.cpp   liens attaquant → joueur ou planeswalker
│   ├── DeclarerBloqueurs.hpp/.cpp    liens bloqueur → attaquant
│   ├── RepartirDegats.hpp/.cpp       attaquant, dégâts par bloqueur
│   ├── Choisir.hpp/.cpp              réponse à un ChoixEnAttente
│   ├── GarderMain.hpp/.cpp
│   ├── Mulligan.hpp/.cpp
│   ├── Abandonner.hpp/.cpp
│   └── DebutDePartie.hpp/.cpp        lancée par Partie à la création, jamais par un joueur
│
├── store/                            le passage entre l'Etat et le store CHR++
│   ├── TraceActive.hpp               TRACE de CHR++ derrière un booléen
│   ├── Enregistreur.hpp/.cpp         reçoit les traces CHR++ d'un appliquer → LigneDeTrace
│   ├── Projection.hpp/.cpp           Etat → faits : une fonction par partie de l'état
│   └── Relecture.hpp/.cpp            faits → Etat : une fonction par fait de base, appelée par regles/99_relire.chrpp
│
├── partie/                           le chemin d'une action
│   ├── Partie.hpp/.cpp               appliquer, essayer, ciblesPossibles
│   ├── Resultat.hpp                  accepté, ou refusé avec la raison
│   ├── MiseEnPlace.hpp/.cpp          l'Etat de départ : un objet par carte des decks, bibliothèques mélangées
│   └── Hasard.hpp/.cpp               tirer un nombre, mélanger : graine et tirages propres à chaque partie
│
├── journal/                          ce qui s'est passé
│   ├── Evenement.hpp
│   ├── Journal.hpp/.cpp              ajouter (appelée depuis les règles), annulerDepuis
│   └── LigneDeTrace.hpp              un fait du joueur, une règle exécutée, un fait ajouté ou retiré, et l'événement lié
│
├── textes/                           l'interface : codes → mots et phrases ; le seul dossier qui contient du texte
│   ├── NomsDesCodes.hpp/.cpp         nom d'un mot-clé, d'une zone, d'une étape… ; compteur (1, 1) → "+1/+1"
│   ├── TextesDesRefus.hpp/.cpp       refus → clé pour l'API ("bloqueur_vol") et phrase pour le joueur
│   ├── TextesDesEvenements.hpp/.cpp  événement → phrase : un gabarit par code
│   ├── TextesDesFaits.hpp/.cpp       fait d'une trace → noms à la place des numéros : une ligne par contrainte décrite
│   └── Explication.hpp/.cpp          la chaîne des causes d'un événement, en phrases
│
├── regles/                           les règles CHR++ du jeu, une thématique par fichier (§9)
│   ├── 00_store.chrpp … 99_relire.chrpp
│
├── editions/                         ce qui est propre à un set : un dossier par édition
│   └── kaladesh/
│       ├── Kaladesh.hpp              code du set ("kld"), de ses jetons ("tkld"), nombre de cartes (264)
│       ├── Cartes.hpp                carte_animation_module = 194… et cartes_a_regles_propres : les cartes qui ont des règles propres
│       ├── cartes_non_gerees.md      écrit par test_couverture : ce qui reste, par fichier de cartes
│       ├── TextesPropres.hpp/.cpp    textes trop particuliers pour la lecture générale
│       ├── regles/                   80_cartes_blanches.chrpp … 86_cartes_artefacts.chrpp : couleurs qui en ont besoin
│       └── test/                     test_couverture.cpp, Scenario.hpp (parties préparées), un test par thème
│
└── test/
    ├── Test.hpp/.cpp                 verifier(), fabriquer une carte, un état de départ
    ├── test_aller_retour.cpp         chaque fait de base fait l'aller-retour sans perte
    └── test_<thème>.cpp              un fichier par fichier de règles : test_tour.cpp, test_blocage.cpp…
```

Les règles générales (`regles/`, y compris énergie, véhicules, planeswalkers…) valent pour tout set qui a ces mécaniques. Une édition n'ajoute que ses cartes : ses fichiers `8x` et ses tests sont trouvés par CMake (`editions/*/regles/*.chrpp`, `editions/*/test/test_*.cpp`). Pour un deuxième set, deux points restent à trancher : l'identité d'une carte n'est que son numéro de collection (`carte(O, N)`, aussi utilisé par la règle des légendes), et `cartes/Jetons.cpp` lit les constantes de Kaladesh.

Qui utilise qui (jamais dans l'autre sens), sans compter le store généré :

| Dossier | Utilise |
|---|---|
| `partie/` | `store/`, `actions/`, `journal/`, `etat/` |
| `store/` | `etat/`, `cartes/`, `codes/` |
| `actions/` | `etat/` (pour `Cible`), `codes/` |
| `textes/` | `etat/`, `journal/`, `codes/` |
| `etat/` | `cartes/`, `codes/` |
| `cartes/` | `codes/` |
| `journal/`, `codes/` | rien |

Le backend utilise `partie/`, `actions/`, `etat/` et `textes/`.

**Le store généré** (le C++ que `chrppc` écrit à partir de `regles/`) est à part :

- Ses règles appellent `journal.ajouter`, `hasard.tirer` et `relecture.vie`. Il inclut donc `journal/Journal.hpp`, `partie/Hasard.hpp` et `store/Relecture.hpp`.
- Il n'est inclus que dans des `.cpp` : `partie/Partie.cpp`, `store/*.cpp`, les `.cpp` d'`actions/` et ceux de `cartes/Capacite*`. Ces `.cpp` utilisent donc aussi, à travers lui, `store/` et `partie/`.
- Les en-têtes `.hpp` le déclarent seulement (`class REGLES;`). Il n'y a donc pas de boucle entre les en-têtes, et le backend ne voit jamais CHR++ (testé).
- `etat/` ne connaît pas le store : ce sont de simples données, que `store/` projette et relit.

---

## 4. Je cherche… j'ouvre…

| Je cherche | J'ouvre |
|---|---|
| le code d'un mot-clé, d'une zone, d'un refus | `codes/MotsCles.hpp`, `codes/Zones.hpp`, `codes/Refus.hpp` |
| pourquoi un blocage est refusé | `regles/51_blocage.chrpp` |
| ce que fait le lien de vie | `regles/44_degats.chrpp` |
| les règles propres à Animation Module | `editions/kaladesh/regles/86_cartes_artefacts.chrpp`, section « Animation Module » |
| comment « draw two cards » devient un effet | `cartes/LectureEffets.cpp` |
| quels faits décrivent un joueur dans le store | `store/Projection.cpp`, `projeterJoueur` (et §8 ci-dessous) |
| ce que le joueur envoie pour attaquer | `actions/DeclarerAttaquants.hpp` |
| la phrase affichée pour un refus | `textes/TextesDesRefus.cpp` |
| comment une action est jouée | `partie/Partie.cpp`, `jouer` |

---

## 5. Les codes : des entiers aux noms lisibles

### Un fichier par famille, des noms `famille_nom`

`codes/MotsCles.hpp` :

```cpp
// mots-clés lus dans données Scryfall
#pragma once

const int mot_cle_vol = 0;
const int mot_cle_portee = 1;
const int mot_cle_vigilance = 2;
const int mot_cle_lien_de_vie = 3;
const int mot_cle_celerite = 4;
const int mot_cle_defenseur = 5;
// …
```

Ce sont des `const int` : un argument de contrainte CHR++ est un entier, et la constante s'écrit telle quelle dans la tête d'une règle, sans conversion. C'est testé : `a_mot_cle(A, mot_cle_vol)` compile et ne retient que les objets qui volent. Le même nom sert donc dans l'`Etat`, dans les règles et dans les tests. Le nom de famille évite les confusions : l'étape `etape_attaquants` et la décision `decision_attaquants` sont deux codes différents.

| Fichier | Exemples | Remarque |
|---|---|---|
| `Zones.hpp` | `zone_bibliotheque`, `zone_main`, `zone_champ_de_bataille`, `zone_cimetiere`, `zone_exil`, `zone_pile` | |
| `Etapes.hpp` | `etape_degagement` … `etape_nettoyage` | treize étapes |
| `Types.hpp` | `type_terrain`, `type_creature`, `type_artefact`, `type_vehicule`, `type_aura`, `type_equipement`, `type_legendaire`… | un fait par type : `type(O, type_creature)` |
| `MotsCles.hpp` | `mot_cle_vol`, `mot_cle_menace`, `mot_cle_initiative`… | Fabricate 2, Crew 3, Equip {2} deviennent des capacités, pas des mots-clés |
| `Couleurs.hpp` | `couleur_blanc` … `couleur_incolore`, `nombre_de_couleurs` | indice dans `Joueur::mana` et `Cout::couleurs` |
| `Durees.hpp` | `duree_fin_du_tour`, `duree_tant_que_source`, `duree_permanente` | |
| `Decisions.hpp` | `decision_priorite`, `decision_attaquants`, `decision_bloqueurs`, `decision_repartition`, `decision_choix`, `decision_mulligan` | `attente(J, D)` |
| `GenresDeChoix.hpp` | `choix_defausse`, `choix_surveillance`, `choix_oui_non`, `choix_mode`, `choix_ordre`, `choix_legende`, `choix_fabrication`, `choix_cible` | |
| `GenresDEffets.hpp` | `effet_piocher`, `effet_gagner_vie`, `effet_infliger_degats`, `effet_detruire`, `effet_exiler`, `effet_creer_jeton`, `effet_gagner_energie`… | ce que `LectureEffets` reconnaît |
| `Declencheurs.hpp` | `declencheur_arrive_en_jeu`, `declencheur_meurt`, `declencheur_attaque`, `declencheur_debut_entretien`, `declencheur_sort_lance`… | |
| `Refus.hpp` | `refus_aucun` (= 0), `refus_pas_ta_priorite`, `refus_bloqueur_vol`…, `nombre_de_refus` | 0 veut dire « accepté » |
| `Evenements.hpp` | `evenement_engage`, `evenement_degats_joueur`, `evenement_lien_de_vie`, `evenement_refus`…, `nombre_d_evenements` | le code d'une ligne du journal |
| `ElementsDePile.hpp` | `element_sort` ; les genres de capacités viendront avec leur étape | genre d'un `element_pile` |

Les cartes qui ont des règles propres ne sont pas dans `codes/` mais dans leur édition : `editions/kaladesh/Cartes.hpp` (`carte_animation_module = 194`, numéro de collection Kaladesh), avec la liste `cartes_a_regles_propres` lue par `test_couverture`.

Règle de nommage : une constante ne porte jamais le nom d'une contrainte CHR++. Et aucun nom ne commence par `not` : `chrppc` le lit comme une négation.

### Les compteurs

Un compteur qui change la force et l'endurance est décrit par ces deux nombres et par le nombre de compteurs :

```
compteur(12, 1, 1, 2)       % 2 compteurs +1/+1
compteur(12, -1, -1, 1)     % 1 compteur -1/-1
```

- Le calcul de la force ajoute `nombre × force` et `nombre × endurance` : il n'a pas besoin de savoir ce qu'est un « +1/+1 ».
- Une règle qui parle d'un genre de compteur le reconnaît à ses deux nombres : « +1/+1 et -1/-1 s'annulent » (704.5q) porte sur `compteur(O, 1, 1, N)` et `compteur(O, -1, -1, M)`.
- `textes/NomsDesCodes.cpp` écrit `"+1/+1"` pour l'interface.
- La loyauté d'un planeswalker et l'énergie d'un joueur ont leurs propres faits : `loyaute(O, N)`, `energie(J, N)`.

---

## 6. Les classes C++

Chaque champ d'une classe de `etat/` correspond à un fait du §8. Une étape du plan (§12) qui ajoute un champ ajoute aussi son fait et sa ligne dans le test d'aller-retour.

### cartes/ : ce qui est imprimé

`cartes/Carte.hpp` :

```cpp
struct Carte {
    int numero = 0;                         // numéro de collection
    std::vector<int> types;
    std::vector<int> motsCles;
    int force = 0;                          // « * » vaut 0
    int endurance = 0;
    int loyaute = 0;
    Cout cout;
    std::vector<Effet> effets;              // éphémère ou rituel
    std::vector<std::shared_ptr<const Capacite>> capacites;

    // affichage seulement
    std::string nom;                        // anglais
    std::string nomAffiche, typeAffiche, texteAffiche, image;
};
```

`cartes/Capacite.hpp` :

```cpp
class REGLES;                               // store CHR++

class Capacite {
public:
    virtual ~Capacite() = default;
    virtual void projeter(int objet, int numero, REGLES& store) const = 0;   // numero : rang sur carte
};
```

`cartes/CapaciteDeclenchee.hpp` :

```cpp
class CapaciteDeclenchee : public Capacite {
public:
    CapaciteDeclenchee(int declencheur, bool facultative, std::vector<Effet> effets);
    void projeter(int objet, int numero, REGLES& store) const override;
private:
    int declencheur_;
    bool facultative_;
    std::vector<Effet> effets_;
};
```

La lecture du texte (`LectureCapacites`, `LectureEffets`, `LectureCibles`) fabrique ces objets **une fois**, au chargement. Une ligne que le moteur ne sait pas lire est signalée par `test_couverture.cpp`, qui écrit `editions/kaladesh/cartes_non_gerees.md`. La carte reste alors jouable. Si sa phrase revient sur d'autres cartes, on l'apprend à la lecture ; sinon ses règles propres vont dans `editions/kaladesh/regles/8x_cartes_*.chrpp`, et son numéro dans `cartes_a_regles_propres` : `test_couverture` la compte alors comme gérée.

### etat/ : la partie entre deux décisions

`etat/Objet.hpp` :

```cpp
struct Compteur {
    int force = 0;
    int endurance = 0;
    int nombre = 0;
};

struct Objet {
    int id = 0;
    std::shared_ptr<const Carte> carte;
    int proprietaire = 0;
    int controleur = 0;
    int zone = zone_bibliotheque;
    int position = 0;                       // 0 = dessus de bibliothèque
    bool engage = false;
    int arriveAuTour = 0;
    int degatsMarques = 0;
    bool blesseParContactMortel = false;
    bool jeton = false;
    int attacheA = -1;                      // aura ou équipement
    int loyaute = 0;
    int loyauteActiveeAuTour = 0;
    std::vector<Compteur> compteurs;
};
```

`etat/Joueur.hpp` :

```cpp
struct Joueur {
    std::string nom;                        // affichage
    int vie = 20;
    int energie = 0;
    int terrainsJoues = 0;
    std::vector<int> mana = std::vector<int>(nombre_de_couleurs, 0);
    bool aPiocheDansUneBibliothequeVide = false;
    int mulligans = 0;
    bool aPerdu = false;
};
```

`etat/Etat.hpp` :

```cpp
struct Etat {
    std::vector<Joueur> joueurs;
    std::vector<Objet> objets;              // indexé par id
    int tour = 1;
    int joueurActif = 0;
    int etape = etape_principale_1;
    int joueurAttendu = 0;
    int decisionAttendue = decision_priorite;
    int passesDePriorite = 0;
    std::vector<ElementPile> pile;          // sommet = dernier
    std::vector<Attaque> combat;
    std::vector<EffetContinu> effets;
    std::vector<DeclencheurEnAttente> declencheurs;
    ChoixEnAttente choix;
    bool partieTerminee = false;
    int vainqueur = -1;

    std::vector<int> dans(int joueur, int zone) const;   // objets de zone, triés par position
};
```

Chaque objet a **sa zone et sa position**, au lieu de listes d'identifiants rangées par joueur. Un objet donne ainsi un fait `objet(O, J, Z)` et un fait `position(O, P)`. `dans(joueur, zone)` reconstruit la liste pour l'affichage.

### actions/ : une classe par action

`actions/Action.hpp` :

```cpp
class REGLES;

class Action {
public:
    virtual ~Action() = default;
    virtual void demander(int joueur, REGLES& store) const = 0;   // ajoute contrainte demande_… dans store
};
```

`actions/DeclarerBloqueurs.hpp` :

```cpp
class DeclarerBloqueurs : public Action {
public:
    explicit DeclarerBloqueurs(std::vector<Lien> blocages);   // bloqueur → attaquant
    void demander(int joueur, REGLES& store) const override;
private:
    std::vector<Lien> blocages_;
};
```

Chaque classe ne déclare que ses propres champs : `JouerTerrain` a un objet, `LancerSort` un objet, X, un mode et des cibles. `demander` traduit l'action en contraintes : `DeclarerBloqueurs` ajoute un `demande_blocage(B, A)` par lien, puis `fin_bloqueurs`. Le backend construit la bonne classe dans la route correspondante.

### partie/ : le seul point d'entrée

`partie/Resultat.hpp` :

```cpp
struct Resultat {
    bool accepte = false;
    int refus = refus_aucun;
    int valeurDuRefus = 0;          // ex. mana manquant
    int premierEvenement = 0;       // numéro dans journal
};
```

`partie/Partie.hpp` :

```cpp
class Partie {
public:
    Partie(const std::vector<Deck>& decks, unsigned graine);
    explicit Partie(const Etat& depart);                        // tests

    Resultat appliquer(int joueur, const Action& action);
    Resultat essayer(int joueur, const Action& action) const;   // sans rien changer
    std::vector<Cible> ciblesPossibles(int joueur, int objet, int capacite) const;

    const Etat& etat() const;
    const Journal& journal() const;

private:
    Resultat jouer(int joueur, const Action& action, Etat& etat, Journal& journal, Hasard& hasard) const;

    Etat etat_;
    Journal journal_;
    Hasard hasard_;
};
```

`partie/Hasard.hpp` :

```cpp
class Hasard {
public:
    explicit Hasard(unsigned graine);
    int tirer(int max);                     // 0 … max-1
    void melanger(std::vector<int>& objets);
private:
    unsigned graine_;
    int tirages_ = 0;
};
```

`partie/Hasard.cpp` :

```cpp
int Hasard::tirer(int max) {
    std::srand(graine_ + tirages_);
    tirages_++;
    return std::rand() % max;
}
```

`std::rand` seul garde son état caché, commun à tout le programme : une copie de `Hasard` ne le copierait pas. Ici, chaque tirage repart de `std::srand(graine + nombre de tirages déjà faits)`. Le résultat ne dépend donc que de deux nombres rangés dans l'objet, et copier un `Hasard` copie aussi son tirage (testé) :

- `essayer` tire sur une copie : un essai ne change pas les tirages de la vraie partie ;
- rejouer la sauvegarde (graine + requêtes, §11) redonne les mêmes mélanges, quel que soit le nombre d'essais faits pour griser les boutons.

### store/, journal/, textes/

`store/Relecture.hpp` :

```cpp
// reconstruit Etat depuis faits de base
class Relecture {
public:
    explicit Relecture(const Etat& avant);  // garde cartes et noms

    void vie(int joueur, int points);
    void objet(int id, int controleur, int zone);
    void engage(int id);
    void compteur(int id, int force, int endurance, int nombre);
    void refus(int code, int valeur);
    // …

    const Etat& etat() const;
    bool aRefuse() const;
    int codeDuRefus() const;
    int valeurDuRefus() const;
};
```

`journal/Journal.hpp` :

```cpp
struct Journal {
    std::vector<Evenement> evenements;
    int ajouter(int code, int cause, int a = 0, int b = 0, int c = 0, int d = 0);   // renvoie numéro d'événement
    void annulerDepuis(int numero);
};
```

---

## 7. Le chemin d'une action

`partie/Partie.cpp` :

```cpp
Resultat Partie::jouer(int joueur, const Action& action, Etat& etat, Journal& journal, Hasard& hasard) const {
    Resultat resultat;
    resultat.premierEvenement = journal.evenements.size();
    Relecture relecture(etat);
    chr::Shared_obj<REGLES> store = REGLES::create(journal, hasard, relecture);

    projeter(etat, *store);
    store->demandeur(joueur);
    action.demander(joueur, *store);        // en dernier : déclenche règles
    store->relire();

    if (relecture.aRefuse()) {
        journal.annulerDepuis(resultat.premierEvenement);
        resultat.refus = relecture.codeDuRefus();
        resultat.valeurDuRefus = relecture.valeurDuRefus();
        journal.ajouter(evenement_refus, -1, resultat.refus, resultat.valeurDuRefus);
        return resultat;
    }
    etat = relecture.etat();
    resultat.accepte = true;
    return resultat;
}

Resultat Partie::appliquer(int joueur, const Action& action) {
    return jouer(joueur, action, etat_, journal_, hasard_);
}

Resultat Partie::essayer(int joueur, const Action& action) const {
    Etat etat = etat_;
    Journal journal = journal_;
    Hasard hasard = hasard_;
    return jouer(joueur, action, etat, journal, hasard);
}
```

- **Trois temps** : `projeter` écrit les faits de base, puis `deduire(O)` pour chaque objet ; vient ensuite la demande (`demandeur`, puis `action.demander`) ; enfin `relire()` recopie l'état final dans `relecture`.
- La demande vient **en dernier** : une règle ne se déclenche que lorsque sa contrainte active arrive, et elle doit alors trouver tous les autres faits déjà dans le store. C'est vérifié : une demande ajoutée avant les mots-clés est acceptée à tort.
- **La relecture passe par des règles CHR++** (`regles/99_relire.chrpp`) qui appellent des fonctions C++ simples : `relire(), vie(J, V) ==> relecture.vie(J, V);;`. On n'a ainsi besoin ni d'itérateurs ni de `std::get` pour lire le store, et le C++17 suffit (testé).
- **Un refus** ne change ni l'`Etat` ni le journal : les événements de l'action sont annulés, et seule une ligne `evenement_refus` est ajoutée. `essayer` travaille sur des copies (y compris du hasard, §6), donc la vraie partie ne change jamais.
- Le store reçoit trois objets C++ : le `journal` (écrire une ligne), le `hasard` (mélanger, tirer) et la `relecture` (recevoir l'état final).
- `ciblesPossibles` suit le même chemin, avec une question au lieu d'une action : `question_cibles(J, O, C)`. Les règles de `41_cibles.chrpp` répondent par des `cible_possible(…)`, relues de la même façon.

---

## 8. Le contrat entre l'Etat et le store

`store/Projection.cpp` écrit ces faits ; `regles/99_relire.chrpp` et `store/Relecture.cpp` les relisent. Un fait « si vrai » ou « si > 0 » n'est projeté que dans ce cas ; à la relecture, son absence remet le champ à sa valeur par défaut. L'étape indique quand le fait arrive dans le plan (§12).

| Partie de l'état | Faits de base (projetés puis relus) | Étape |
|---|---|---|
| partie | `tour(T)`, `joueur_actif(J)`, `etape(E)`, `attente(J, D)`, `passes(N)`, `partie_terminee`, `vainqueur(J)` | 0, 1, 5 |
| joueur | `vie(J, V)`, `energie(J, N)`, `terrains_joues(J, N)`, `mana(J, Couleur, N)`, `a_pioche_dans_le_vide(J)`, `mulligans(J, N)`, `a_perdu(J)` | 0 à 9 |
| objet | `objet(O, J, Zone)`, `proprietaire(O, J)`, `position(O, P)`, `engage(O)`, `arrive_au_tour(O, T)`, `degats_marques(O, N)`, `blesse_par_contact_mortel(O)`, `compteur(O, F, E, N)`, `jeton(O, Carte)`, `attache_a(O, Cible)`, `loyaute(O, N)`, `loyaute_activee_au_tour(O, T)` | 0 à 8 |
| pile | `element_pile(E, Position, Genre, Source, Controleur, Capacite, X, Mode)`, `cible_element(E, Rang, EstUnJoueur, Id)` | 3, 6 |
| combat | `attaque(A, J)`, `attaque_planeswalker(A, P)`, `bloque(B, A)`, `repartition(A, B, N)` | 4, 8 |
| effets continus | `bonus(O, F, E, Duree, Source)`, `effet_mot_cle(O, M, Duree, Source)`, `effet_type(O, T, Duree, Source)`, `prevention_combat(Duree, Source)` | 6, 7 |
| déclencheurs | `declencheur_en_attente(Source, Capacite, Controleur)` | 7 |
| choix | `choix_en_attente(J, Genre, Source, Capacite, Min, Max)`, `option(Rang, Valeur)`, `choix_reprise(E, RangDEffet)` (résolution suspendue) | 6, 7 |

**Faits de carte** : projetés, jamais relus, puisqu'une carte ne change pas. Ce sont `carte(O, Numero)`, `type(O, T)`, `mot_cle_imprime(O, M)`, `stats_imprimees(O, F, E)`, `loyaute_imprimee(O, N)`, `cout(O, Couleur, N)`, `cout_generique(O, N)`, `cout_x(O, N)` (nombre de {X}) et les faits écrits par chaque `Capacite::projeter` (`capacite_mana(O, N, Couleur)`, `capacite_activee(O, N, …)`, `declencheur(O, N, D)`, `effet_capacite(O, N, Genre, Quantite)`…). Un remplacement donne `remplacement(O, Genre, Sauf)` (codes/Remplacements.hpp). Une capacité statique donne `capacite_passive(O, N, Qui, Condition)`, `capacite_passive_type`, `capacite_passive_bonus`, `capacite_passive_mot_cle` (codes/Statiques.hpp). Une capacité déclenchée donne `declencheur(O, N, Genre, Quoi)` (codes/Declencheurs.hpp). « Equip {N} » est une capacité activée d'effet `effet_attacher` ; « Enchant … » donne l'exigence de cible du sort d'aura. Une capacité de loyauté donne `capacite_loyaute(O, N, Cout)` ; un planeswalker, `loyaute_imprimee(O, N)`. Un Crew donne `equipage(O, N, Force)`. Un coût en énergie donne `cout_energie_capacite(O, N, Q)`. Une capacité activée donne `capacite_activee(O, N, Engager, Sacrifier, CommeUnRituel)`, `cout_capacite(O, N, Couleur, Q)` et `cout_generique_capacite(O, N, G)`. Les sorts (capacité -1) et capacités donnent aussi `effet(O, Capacite, Rang, Genre, Quantite, Sujet, Cible, Force, Endurance, Valeur)`, `exigence(O, Capacite, Rang)` avec ses conditions `exigence_…(O, Capacite, Rang, …)`, et `valeur_de_mana(O, N)` ; `effet_facultatif(O, Capacite, Rang)` (« you may »), `modes(O, N)` (le mode M d'un sort modal est projeté comme capacité -2 - M) et `carte(O, Numero)` (règle des légendes) ; pour les jetons, `modele_type(K, T)`, `modele_stats(K, F, E)`, `modele_mot_cle(K, M)` (carte `Etat::jetons[K]`) et `prochain_objet(N)`.

**Faits déduits** (`a_mot_cle`, `stats`, `mal_d_invocation`…), **demandes** (`demande_…`, précédées de `demandeur(J)`, qui refuse tout une fois la partie finie ; `paiement_choisi(J, Couleur, N)` accompagne `demande_lancer_sort` quand le joueur choisit son paiement), **questions** (`question_…`) et **événements** (`evt_…`) : jamais relus. Seuls les faits de base et `refus(R, V)` le sont.

Le **test d'aller-retour** projette un état complet, ajoute une demande qu'aucune règle ne traite, relit, et vérifie qu'on retrouve exactement l'état de départ. Un fait oublié dans `Projection.cpp`, dans `99_relire.chrpp` ou dans `Relecture.cpp` le fait échouer.

---

## 9. Les règles CHR++

### Des fichiers par thème, recollés en un seul store

Toutes les règles doivent vivre dans **un seul store** pour s'enchaîner, et `chrppc` ne lit qu'un fichier. CMake recolle donc les fichiers de `regles/` et de `editions/*/regles/` dans l'ordre de leur numéro (le nom du fichier, quel que soit son dossier), dans `build/regles/Regles.chrpp`, avant d'appeler `chrppc` (testé).

- **Le numéro donne l'ordre**, et l'ordre est la priorité des règles. Chaque fichier déclare ses propres contraintes (`<chr_constraint>`) en tête, puis ses règles : tout ce qui concerne un thème est au même endroit (testé).
- **Une contrainte par ligne, son sens en commentaire** : après `//`, un mot par argument, dans l'ordre (`objet(+int, +int, +int)  // objet, contrôleur, zone`). Vocabulaire commun (cause, capacité, élément) en tête de `00_store.chrpp`.
- **Le nom d'une règle dit ce qui se passe quand elle s'exécute** (`carte_piochee`, `terrain_deja_joue`, `verifications_finies`), sans abréviation : il s'affiche dans les traces du journal.
- **Une erreur de `chrppc`** donne la ligne dans le fichier recollé, avec le texte de la ligne fautive. Chaque fichier commence par un commentaire à son nom, ce qui permet de s'y retrouver (`chrppc` ne comprend pas `#line`).

| Fichier | Contenu |
|---|---|
| `00_store.chrpp` | ouverture du store (paramètres `journal`, `hasard`, `relecture`), faits de base communs, un seul refus gardé |
| `10_caracteristiques.chrpp` | faits déduits : `deduire`, `recalculer`, `a_mot_cle`, `stats`, `mal_d_invocation` |
| `11_effets_continus.chrpp` | bonus, mots-clés et types donnés, capacités statiques, fin des effets « jusqu'à la fin du tour » |
| `20_tour.chrpp` | passage des étapes, dégagement, pioche, nettoyage, réserve vidée, tour suivant |
| `21_priorite.chrpp` | qui a la priorité, passes, résolution du sommet quand les deux passent ; refus « pas ta priorité » |
| `22_mise_en_place.chrpp` | début de partie, premier joueur, mulligan de Londres |
| `30_terrains.chrpp` | jouer un terrain, terrains de plus par tour ; la priorité est redonnée après l'arrivée |
| `31_mana.chrpp` | capacités de mana, réserve |
| `32_couts.chrpp` | payer un coût : mana, X, énergie, engagement |
| `33_reductions_de_cout.chrpp` | générique après réductions, mana payé pendant une résolution |
| `34_couts_a_choisir.chrpp` | coûts payés avec des objets choisis : sacrifier, défausser, renvoyer, exiler |
| `40_sorts.chrpp` | lancer un sort : moment permis (rituel, éphémère, flash), annonce, mise sur la pile |
| `41_cibles.chrpp` | cibles légales, `question_cibles`, revalidation à la résolution |
| `42_resolution.chrpp` | résoudre le sommet : permanent en jeu, sort au cimetière, échec si les cibles sont illégales |
| `43_effets.chrpp` | les effets lus dans le texte : piocher, PV, détruire, exiler, renvoyer, compteurs, jetons, surveillance… |
| `44_degats.chrpp` | infliger des dégâts, quelle que soit la source : marquer, perte de vie, lien de vie, contact mortel |
| `45_deplacements.chrpp` | changer de zone : arriver en jeu, quitter le jeu (attachements, effets), jetons qui disparaissent |
| `46_quantites.chrpp` | nombres calculés à la résolution, conditions |
| `47_filtres_et_choix.chrpp` | objets qui passent un filtre, objets choisis pendant la résolution |
| `48_bibliotheque.chrpp` | cartes du dessus, meule, mélange |
| `49_pile.chrpp` | contrer, copier, changer les cibles, lancer par un effet |
| `50_attaque.chrpp` | déclarer les attaquants : mal d'invocation, célérité, vigilance, défenseur, cible attaquée |
| `51_blocage.chrpp` | déclarer les bloqueurs : vol, portée, menace, bloqueur engagé |
| `52_degats_de_combat.chrpp` | répartition, initiative et double initiative, piétinement |
| `60_capacites_activees.chrpp` | activer une capacité : coût, moment permis, mise sur la pile |
| `61_declencheurs.chrpp` | événement → déclencheur en attente → pile, ordre APNAP |
| `62_choix.chrpp` | poser une question au joueur, reprendre l'effet après `Choisir` |
| `63_remplacements.chrpp` | « au lieu de… » |
| `64_controle_et_copies.chrpp` | contrôle, combat singulier, répartition, exil lié, copies, emblèmes |
| `70_energie.chrpp` … `75_planeswalkers.chrpp` | énergie, fabrication, véhicules, équipements, auras, planeswalkers |
| `editions/kaladesh/regles/80_cartes_blanches.chrpp` … `86_cartes_artefacts.chrpp` | règles propres à une carte, seulement ce que les règles générales ne font pas ; un fichier par couleur qui en a besoin |
| `89_par_defaut.chrpp` | ce qui se passe quand ni une règle générale ni une règle de carte n'a répondu |
| `90_actions_d_etat.chrpp` | 0 PV, pioche dans une bibliothèque vide, dégâts létaux, endurance 0, loyauté 0, légendes, auras sans cible, +1/+1 contre -1/-1 |
| `95_refus_par_defaut.chrpp` | toute demande restante est refusée |
| `99_relire.chrpp` | recopie les faits de base et le refus vers `relecture`, puis ferme le store |

### Conventions

- **Noms des contraintes** : faits de base et de carte comme au §8 ; `demande_…` pour une action, `question_…` pour une question, `evt_…` pour un événement, `refus(R, V)` pour la réponse « non ».
- **Un motif de refus = un code** (`refus_bloqueur_vol`). Le premier refus posé est gardé, les suivants sont ignorés (règle de `00_store.chrpp`). Un refus suffit pour jeter tout le store : ce qui s'enchaîne ensuite ne compte pas.
- **Schéma « exceptions, puis refus par défaut »** et **contraintes « à retirer si… »** : voir `modele_chr.md` §6.
- **Le journal** : `journal.ajouter(code, cause, …)` renvoie le numéro de l'événement, que l'événement garde comme premier argument : `evt_degats(journal.ajouter(evenement_degats_joueur, -1, S, P, N), S, P, N)`.

### Faits déduits : `deduire(O)` et `recalculer(O)`

Les faits déduits ne se calculent qu'à partir de `deduire(O)`. Une règle qui change un fait de base en cours d'enchaînement ajoute `recalculer(O)`, qui efface les faits déduits de l'objet puis les recalcule. Ce schéma a été testé avec des compteurs ajoutés et un mot-clé perdu en cours d'enchaînement.

```
% 10_caracteristiques.chrpp
stats_de_base        @ deduire(O), stats_imprimees(O, F, E) ==> stats(O, F, E);;
stats_compteurs      @ deduire(O), compteur(O, F, E, N) ==> ajout_stats(O, N * F, N * E);;
mot_cle_de_base      @ deduire(O), mot_cle_imprime(O, M) ==> a_mot_cle(O, M);;
passer_aux_capacites_passives @ deduire(O) <=> true;;
mot_cle_unique       @ a_mot_cle(O, M) \ a_mot_cle(O, M) <=> true;;
stats_ajoutees       @ ajout_stats(O, DF, DE), stats(O, F, E) <=> stats(O, F + DF, E + DE);;

oublier_stats        @ recalculer(O) \ stats(O, _, _) <=> true;;
oublier_mots_cles    @ recalculer(O) \ a_mot_cle(O, _) <=> true;;
refaire_le_calcul    @ recalculer(O) <=> deduire(O);;
```

### Exemples

```
% 51_blocage.chrpp
blocage_vol_par_vol    @ a_mot_cle(A, mot_cle_vol), a_mot_cle(B, mot_cle_vol)    \ demande_blocage(B, A) <=> bloque(B, A);;
blocage_vol_par_portee @ a_mot_cle(A, mot_cle_vol), a_mot_cle(B, mot_cle_portee) \ demande_blocage(B, A) <=> bloque(B, A);;
blocage_vol_impossible @ a_mot_cle(A, mot_cle_vol) \ demande_blocage(B, A) <=> refus(refus_bloqueur_vol, 0);;
blocage_accepte        @ demande_blocage(B, A) <=> bloque(B, A);;

% 99_relire.chrpp
relire_vie             @ relire(), vie(J, V) ==> relecture.vie(J, V);;
relire_bloque          @ relire(), bloque(B, A) ==> relecture.bloque(B, A);;
relire_refus           @ relire(), refus(R, V) ==> relecture.refus(R, V);;
relecture_finie        @ relire() <=> true;;
```

---

## 10. Ce qu'on reprend de l'ancien moteur

| Ancien moteur (supprimé, dans l'historique git) | Nouveau moteur |
|---|---|
| `Etat.hpp/.cpp` | `etat/` : les mêmes informations, découpées en un fichier par partie, en codes entiers, avec zone + position par objet ; sans `modeBac` ni les champs propres à l'arbitre C++ |
| `Carte.hpp/.cpp`, `Cout.cpp` | `cartes/Carte.hpp`, `cartes/Cout.cpp`, `cartes/Traduction.cpp` : textes traduits en codes au chargement |
| `Capacite.cpp`, `Ciblage.cpp` | `cartes/LectureCapacites.cpp`, `LectureEffets.cpp`, `LectureCibles.cpp` et les classes `Capacite…` |
| `io/DeckRepository.cpp`, `Jetons.cpp` | `cartes/Chargement.cpp`, `cartes/Jetons.cpp` |
| `Journal.hpp`, `Evenement.hpp` | `journal/` : un code et des valeurs entières au lieu de noms et d'une `map` de chaînes |
| `Explicateur.cpp`, `Libelles.cpp` | `textes/` : gabarits de phrases, chaîne des causes |
| `Action.hpp` (une `struct` plate) | `actions/` : une classe fille par action, sans les actions de bac à sable |
| `ArbitreBasique.cpp` (89 motifs de refus, réactions, actions d'état, résolution), `regles/Tools.cpp`, `regles/Regles.chrpp` | traduits règle par règle dans `regles/` ; le tableau « Qui fait quoi » de son README (`git show 936c887:archive/moteur_v1/README.md`) dit où chercher |
| `Arbitre`, `ArbitreChr`, `Executeur`, `Operation`, `Script`, `Options`, `Game` | **non repris** : `Partie` et `regles/` les remplacent |
| `io/SauvegardeJson.cpp` | non repris : le backend sauvegarde lui-même (§11) |
| `Couverture.cpp`, `console/rapport.cpp` | `editions/kaladesh/test/test_couverture.cpp` |
| `console/` | non repris : pas de console |

---

## 11. Le backend et le front

- **Jusqu'à la bascule**, le backend compilait l'ancien moteur. **Depuis la bascule (B.2)**, il compile `moteur/` ; les routes dont l'action n'existe pas encore répondent `pas_encore_gere`.
- **À la bascule** (après l'étape 5 du §12), `backend/services/JeuService` est réécrit sur `Partie`, `Etat` et `textes/`. Chaque route construit sa classe d'action (`DeclarerBloqueurs`…). Le contrat JSON (`openapi.yaml`) est gardé autant que possible pour que le front change peu : les compteurs restent envoyés en `{"+1/+1": 2}`, écrits par `textes/NomsDesCodes`.
- **La sauvegarde** est la graine et la liste des requêtes reçues (route + JSON). Le backend la garde et la rejoue. Le moteur n'a donc ni historique ni conversion JSON.
- **Griser les boutons** (carte jouable, mana qui manque, X maximum) : le backend appelle `Partie::essayer` pour chaque carte de la main et chaque capacité en jeu. Ce sont les mêmes règles qu'au vrai coup, rien n'est recopié en C++. Le coût (une projection par essai) est mesuré à l'étape 0.
- **L'ancien moteur** a été supprimé à la fin de l'étape 10 ; l'historique git le garde.

---

## 12. Ordre de construction

Chaque étape ajoute ses champs à l'`Etat`, ses faits au contrat du §8, ses fichiers de règles et leurs tests. À la fin de chaque étape, le moteur compile et tous les tests passent. `etapes_moteur.md` découpe ces étapes en sessions de travail.

| Étape | Contenu | Fichiers de règles | Fini quand |
|---|---|---|---|
| 0. Squelette | CMake (recollage + `chrppc`), `codes/`, `cartes/Carte` + `Chargement`, `etat/` minimal, `store/`, `partie/`, `journal/` | `00`, `10`, `99` | le test d'aller-retour passe ; le coût d'une projection et d'un `essayer` est mesuré |
| 1. Tour et priorité | étapes, actions de tour, priorité, passes, main de départ | `20`, `21`, début de `22` | deux passes font avancer d'une étape ; le premier joueur ne pioche pas au tour 1 |
| 2. Terrains et mana | jouer un terrain, capacités de mana | `30`, `31` | refus `terrain_deja_joue`, `terrain_hors_phase`… |
| 3. Sorts | coûts, lancer, pile, résolution, déplacements | `32`, `40`, `42`, `45` | une créature lancée arrive en jeu ; refus `mana_insuffisant` avec le manque |
| 4. Combat | attaque, blocage, dégâts de combat, dégâts en général | `44`, `50`, `51`, `52` | l'exemple du Secoureur aérien (`modele_chr.md` §8) est un test |
| 5. Actions d'état | morts, défaite, fin de partie | `90`, `95` | une partie simple se joue jusqu'à la victoire |
| **Bascule** | le backend passe sur `moteur/` | | une partie se joue dans le navigateur |
| 6. Cibles et effets | lecture des effets et des cibles, choix | `41`, `43`, `62` | les éphémères et rituels « simples » marchent (piocher, dégâts ciblés, détruire…) |
| 7. Capacités | activées, déclenchées, statiques, effets continus, remplacements | `11`, `60`, `61`, `63` | les déclencheurs « quand … arrive en jeu » et les seigneurs marchent |
| 8. Kaladesh | énergie, fabrication, véhicules, équipements, auras, planeswalkers | `70` à `75` | un test par mécanique |
| 9. Mise en place | premier joueur, mulligan de Londres | fin de `22` | mulligan jusqu'à une main gardée |
| 10. Cartes | règles propres, couleur par couleur | `editions/kaladesh/regles/80` à `87` | `test_couverture` : 264 cartes sur 264 |

---

## 13. Décisions

**Déjà décidé** (réponses du 10 décembre) :

- une hiérarchie de dossiers et de fichiers par rôle ; l'héritage là où il simplifie (actions, capacités) ; des codes nommés `famille_nom` ; peu de commentaires, courts et sans articles (§1) ; pas de console ;
- nouveau moteur dans `moteur/`, ancien supprimé à la fin de l'étape 10 (§11) ;
- compteurs en `compteur(O, force, endurance, nombre)`, loyauté et énergie à part (§5) ;
- règles propres à une carte repérées par son numéro de collection (`carte_animation_module = 194`) et rangées par couleur (§9), dans le dossier de leur édition (`editions/kaladesh/`, décidé le 14 décembre) ;
- journal et refus en codes entiers ; la clé texte pour l'API et la phrase ne sont que dans `textes/` ;
- zone et position par objet dans l'`Etat` (§6) ;
- relecture par `99_relire.chrpp`, qui appelle `Relecture` fait par fait (§7) ;
- règles en fichiers numérotés, recollés par CMake (§9) ;
- sauvegarde gérée par le backend, qui rejoue les requêtes : le moteur ne garde pas d'historique (§11) ;
- boutons grisés avec `Partie::essayer` (§11) ;
- un `Hasard` par partie, qui se copie avec elle (§6) ;
- bascule après l'étape 5 : le jeu dans le navigateur fait un temps moins que le v1, mais chaque étape suivante s'y teste.

**Notions C++ utilisées** : toutes sont déjà dans le projet ou connues.

- `struct`, `class`, héritage (`virtual`, `override`), `std::vector`, `std::map`, `std::string`, `std::shared_ptr`, `std::unique_ptr`, exceptions, `const int`.
- `chr::Shared_obj<REGLES>`, déjà utilisé dans `ArbitreChr.cpp` du v1 : il s'emploie comme un `shared_ptr`.
- L'API C de SQLite et jsoncpp, comme dans `DeckRepository.cpp` du v1.
- `std::rand` et `std::srand`, comme dans `Etat::tirer` du v1, avec `std::srand` appelé avant chaque tirage (§6).

Il n'y a ni `std::get`, ni itérateur explicite, ni lambda, ni `optional`, ni `using`, et le C++17 suffit.
