# Nouveau modèle du moteur : les règles en CHR++

Ce document décrit le fonctionnement **à venir** du moteur. Il s'adresse à quelqu'un qui connaît le moteur actuel (`recap_classes_moteur.md`) et doit comprendre ce qui change, et pourquoi.

> Statut : proposition, rien n'est encore implémenté. Les exemples suivent la syntaxe de `moteur/regles/Regles.chrpp` mais n'ont pas été compilés avec `chrppc`.

## Sommaire

1. [En une phrase](#1-en-une-phrase)
2. [Le moteur actuel et ses limites](#2-le-moteur-actuel-et-ses-limites)
3. [Le nouveau modèle : une transaction par action](#3-le-nouveau-modèle--une-transaction-par-action)
4. [Qui fait quoi : C++ et CHR++](#4-qui-fait-quoi--c-et-chr)
5. [Les faits du store](#5-les-faits-du-store)
6. [Écrire une règle](#6-écrire-une-règle)
7. [Exemple : la règle du vol](#7-exemple--la-règle-du-vol)
8. [Exemple complet : le Secoureur aérien](#8-exemple-complet--le-secoureur-aérien)
9. [Exemple : un bonus pour les créatures volantes](#9-exemple--un-bonus-pour-les-créatures-volantes)
10. [Modèles écartés](#10-modèles-écartés)
11. [Points ouverts](#11-points-ouverts)
12. [Plan de migration](#12-plan-de-migration)
13. [Correspondance ancien → nouveau](#13-correspondance-ancien--nouveau)

---

## 1. En une phrase

À chaque action d'un joueur, l'état de la partie (`Etat`, en C++) est **projeté** en faits dans un store CHR++ neuf. Les règles CHR++ valident l'action et **enchaînent tous ses effets dans ce store**. À la fin, l'`Etat` est **relu** depuis le store. Le C++ conserve la partie entre deux décisions des joueurs ; CHR++ applique toutes les règles du jeu.

---

## 2. Le moteur actuel et ses limites

### Comment ça marche aujourd'hui

```
le joueur agit
   │
   ▼
① valider    ArbitreChr::valider      store ARBITRE neuf : quelques refus en CHR
   │                                   puis ArbitreBasique (C++) décide du reste
   ▼
② exécuter   Executeur + Operation    modifie l'Etat (C++) et note des événements dans le Journal
   │
   ▼
③ stabiliser Partie::stabiliser       pour CHAQUE événement du journal :
                                         store REACTIONS neuf
                                         + carte(id, contrôleur, nom) pour chaque permanent en jeu
                                         + evt(genre, joueur, objet)
                                         → règles CHR → op.declencher(...) → nouveaux événements
                                         → store détruit
                                      puis actions d'état (C++), puis déclencheurs sur la pile
```

- L'**état** est entièrement en C++ (`Etat`), et c'est le seul endroit où il est stocké.
- Les **règles du jeu** sont surtout en C++ : `ArbitreBasique.cpp` (combat, mots-clés, dégâts, actions d'état) et `regles/Tools.cpp`.
- **CHR++** ne sert qu'à quelques refus (`ARBITRE`) et aux cartes écrites à la main (`REACTIONS`, `EFFETS`, `SUITES`), reconnues par leur nom anglais.
- Un store CHR **ne vit que le temps d'un événement** : il est créé, reçoit quelques faits, répond, puis il est détruit.

### Ses limites

1. **CHR++ ne voit presque rien.** Le store ne reçoit que `carte(id, contrôleur, nom)`. Une règle comme « les créatures avec le vol gagnent +1/+1 » est impossible à écrire en CHR : le vol n'est pas dans le store.
2. **Les règles sont dispersées.** L'effet du vol est dans `Tools.cpp:283` (`peut_bloquer`), appelé depuis `ArbitreBasique.cpp:337`. La vigilance est dans `ArbitreBasique.cpp:675`, le lien de vie à la ligne 702… Il n'y a pas d'endroit unique où lire les règles.
3. **CHR++ n'enchaîne rien.** C'est la boucle C++ `stabiliser` qui enchaîne les événements ; chaque store ne fait que filtrer un événement. L'intérêt de CHR, des effets qui s'enchaînent dans un store qui se remplit, est perdu.

---

## 3. Le nouveau modèle : une transaction par action

```
le joueur agit (lancer un sort, déclarer des attaquants, répondre à un choix…)
   │
   ▼
PROJETER    Etat ──► store neuf
   │        tous les faits de base : objets, zones, mots-clés imprimés, compteurs, effets, joueurs, tour…
   │        + la demande du joueur : demande_attaque(alice, 12, bob)
   ▼
ENCHAÎNER   CHR++ fait tout, dans ce seul store :
   │          validation → effets → événements → déclencheurs → actions d'état → …
   │        les règles ne modifient QUE le store
   │
   ├── refus ? ──► on jette le store : l'Etat n'a pas bougé
   │
   ▼
EXTRAIRE    store ──► nouvel Etat (seulement les faits de base)
   │
   ▼
le jeu attend la décision suivante d'un joueur
```

### Les trois idées clés

1. **Un store par action du joueur.** Il vit pendant tout l'enchaînement qui suit l'action, et il est jeté quand le jeu attend une nouvelle décision : priorité, choix, déclaration.
2. **Pendant l'enchaînement, le store est la seule vérité.** Une règle qui pose un compteur remplace le fait `compteur(...)` dans le store ; elle n'appelle pas le C++ pour modifier l'`Etat`. Les règles suivantes voient tout de suite le nouvel état.
3. **Entre deux décisions, l'`Etat` est la seule vérité.** Le store est relu à la fin, puis jeté. Rien ne reste dans CHR d'une action à l'autre.

### Ce que ça apporte

- **Un enchaînement entièrement en CHR++.** Un événement est une contrainte (`evt_compteur(9, 2)`) qui déclenche directement d'autres règles, dans le même store.
- **Une action est tout ou rien.** Une action refusée en cours de route ne laisse aucune trace : on jette le store, et l'`Etat` est intact.
- **Pas de faits « périmés » d'une action à l'autre.** Comme on repart d'un store vide, les faits déduits (mots-clés, force courante…) sont toujours recalculés à partir de leurs causes.
- **La sauvegarde ne change pas.** Une partie reste une graine + une liste d'actions, rejouées depuis le début.

### Ce qui n'est pas de l'état

Deux choses peuvent rester des appels C++ depuis les règles, parce qu'aucune règle n'a besoin de les relire :

- **le journal** : `op.noter(...)` ajoute une ligne, avec sa cause. Les explications restent donc intactes ;
- **le hasard** : un mélange ou un tirage (`etat.tirer`), pour garder des parties rejouables avec la même graine.

---

## 4. Qui fait quoi : C++ et CHR++

| C++ | CHR++ |
|---|---|
| `Etat` : conserver la partie entre deux décisions | **Toutes les règles du jeu** |
| Projeter l'`Etat` en faits, relire le store en `Etat` | Légalité des actions : poser un terrain, lancer un sort, attaquer, bloquer… |
| `Partie` : attendre la décision suivante, la priorité | Effet des mots-clés : vol, vigilance, lien de vie, piétinement… |
| Parser le texte des cartes (`Capacite`, `Cout`, `Ciblage`) | Caractéristiques courantes : force, endurance, mots-clés obtenus |
| Charger les cartes (SQLite), l'API (Drogon), la console | Déclencheurs, résolution des effets, actions d'état |
| Journal, explications (`Explicateur`), hasard | Règles propres à une carte (Module d'animation…) |

Le **parser** garde son rôle : il transforme le texte en informations structurées (mots-clés, capacités, coûts, déclencheurs). Simplement, au lieu que le C++ s'en serve pour décider, la projection les écrit en faits. **Le parser décrit les cartes, CHR++ décide.**

---

## 5. Les faits du store

### Conventions

- **Un objet est identifié par son id** (`ObjetId`), jamais par son nom. Deux Secoureurs aériens ou trois Servo en jeu sont des objets différents. Le nom est un fait à part, utile pour les règles propres à une carte.
- **Les noms de cartes et les mots-clés sont en anglais** (`"Aerial Responder"`, `"Flying"`), comme dans les données Scryfall (`mots_cles`) et dans le moteur actuel.
- **Une demande et un événement sont deux choses différentes** : `demande_attaque(...)` est ce que le joueur veut faire (et peut être refusé) ; `attaque(...)` ou `evt_...(...)` est ce qui s'est passé.

### Faits de base : projetés depuis l'`Etat`, relus à la fin

Ce sont les seuls faits qui font l'aller-retour avec l'`Etat`.

```
% partie
tour(5)                      joueur_actif(alice)        etape(attaquants)
priorite(alice)              terrains_joues(alice, 0)   pile_vide
vie(alice, 20)               energie(alice, 3)          mana(alice, "W", 2)
taille_bibliotheque(alice, 33)

% un objet
objet(12, alice, champ)                 % id, contrôleur, zone
nom(12, "Aerial Responder")
type(12, "Creature")
stats_imprimees(12, 2, 3)               % force, endurance imprimées
mot_cle_imprime(12, "Flying")
arrive_au_tour(12, 4)
engage(12)                              % seulement s'il est engagé
compteur(12, "+1/+1", 1)
effet_mot_cle(12, "Vigilance")          % donné par un autre effet
bonus(12, 2, 2, fin_du_tour)            % un sort jusqu'à la fin du tour
```

L'**ordre** (bibliothèque, pile, horodatage des effets) est codé avec des numéros de position, par exemple `pile(3, objet(40))`, et relu dans le même ordre.

### Faits déduits : calculés par les règles, jamais relus

```
a_mot_cle(12, "Flying")      % mot-clé imprimé OU obtenu
stats(12, 5, 6)              % force et endurance courantes
mal_d_invocation(12)
```

**Toutes les règles de jeu ne lisent que les faits déduits.** Ainsi, l'effet du vol est écrit une seule fois, quelle que soit l'origine du mot-clé : imprimé sur la carte, donné par un Équipement, par l'Ailier soudé…

### Pourquoi séparer « de base » et « déduit » ?

On pourrait se dire « un compteur +1/+1, on ajoute 1 à la force, et c'est tout ». Ça ne marche pas pour les effets temporaires ou conditionnels :

- un +2/+2 **jusqu'à la fin du tour** : à la fin du tour, il faudrait savoir quoi retirer ;
- « les autres créatures que vous contrôlez gagnent +1/+1 » : si la carte source meurt, il faut retirer le bonus à toutes les créatures ; une créature qui arrive après doit le recevoir ;
- un compteur +1/+1 et un compteur -1/-1 s'annulent (règle 704.5q) ; certaines cartes ajoutent un compteur de chaque type déjà présent : il faut connaître les compteurs, pas seulement le total.

En gardant les **causes** (faits de base) et en recalculant le **résultat** (faits déduits), il n'y a jamais rien à défaire : un effet terminé n'est plus projeté, et la force recalculée redescend toute seule.

---

## 6. Écrire une règle

### Rappel de syntaxe

```
nom @ têtes_gardées \ têtes_retirées <=> garde | corps;;     % simpagation : retire la partie droite
nom @ têtes <=> garde | corps;;                              % simplification : retire toutes les têtes
nom @ têtes ==> garde | corps;;                              % propagation : ne retire rien
```

- La **garde** est une expression C++ (`G == kEvtEntre`, `F > 2`…). Elle **ne peut pas** tester la présence d'une contrainte dans le store : une condition comme « l'objet a le vol » doit être dans les **têtes**, pas dans la garde.
- Les règles sont essayées **dans l'ordre du fichier**. C'est ce qui permet d'exprimer les exceptions.

### Le schéma « exceptions, puis refus par défaut »

CHR n'a pas de négation simple : on ne peut pas écrire « si B n'a **pas** le vol ». On décrit donc :

1. les cas **refusés** pour une raison précise ;
2. les cas **autorisés** ;
3. en dernier, un **refus par défaut** pour tout ce qui reste.

Une demande consommée par une règle n'est plus vue par les suivantes. Le **nom de la règle** qui a refusé sert directement d'explication au joueur (`bloqueur_vol`, `mal_d_invocation`…).

### Une contrainte « à retirer si… »

Autre façon d'exprimer une exception : poser une contrainte, et la faire retirer par une règle placée **avant** celle qui l'utilise.

```
mal_invoc    @ arrive_au_tour(O, T), tour(T) ==> mal_d_invocation(O);;
celerite     @ a_mot_cle(O, "Haste") \ mal_d_invocation(O) <=> true;;     % la célérité annule le mal d'invocation
```

---

## 7. Exemple : la règle du vol

Le vol ne limite pas l'attaque : n'importe quelle créature peut attaquer. Il limite **qui peut bloquer** : une créature avec le vol ne peut être bloquée que par une créature avec le vol ou la portée.

Le joueur demande `demande_blocage(B, A)` : « B bloque A ».

```
% le bloqueur a le vol ou la portée : il peut bloquer une créature volante
blq_vol_ok    @ a_mot_cle(A, "Flying"), a_mot_cle(B, "Flying") \ demande_blocage(B, A) <=> bloque(B, A);;
blq_portee_ok @ a_mot_cle(A, "Flying"), a_mot_cle(B, "Reach")  \ demande_blocage(B, A) <=> bloque(B, A);;
% A vole et aucune des deux règles au-dessus n'a accepté B : refus
blq_vol_refus @ a_mot_cle(A, "Flying") \ demande_blocage(B, A) <=> refuser("bloqueur_vol");;
% A ne vole pas : cas général
blq_ok        @ demande_blocage(B, A) <=> bloque(B, A);;
```

Dans la version complète, les vérifications communes passent **avant** ces règles : le bloqueur est-il engagé, est-ce une créature en jeu du défenseur… (voir l'exemple suivant).

Comparaison avec le moteur actuel, qui fait la même chose en C++ :

```cpp
// moteur/regles/Tools.cpp:283, appelé depuis ArbitreBasique.cpp:337
bool peut_bloquer(const magic::Etat& etat, int bloqueur, int attaquant) {
    ...
    if (a_un_mot_cle(etat, attaquant, "Flying")) {
        return a_un_mot_cle(etat, bloqueur, "Flying") || a_un_mot_cle(etat, bloqueur, "Reach");
    }
    return true;
}
```

---

## 8. Exemple complet : le Secoureur aérien

**Secoureur aérien** (Aerial Responder) : {1}{W}{W}, créature 2/3, **vol, vigilance, lien de vie**.

### La situation

Tour 5 d'Alice, étape de déclaration des attaquants.
- Alice contrôle le Secoureur aérien (objet n° 12). Il est arrivé au tour 4 et il est dégagé.
- Bob contrôle un Ours 2/2 sans capacité (objet n° 30) et une Araignée 1/4 avec la portée (objet n° 31).

### Les faits projetés

```
tour(5)   joueur_actif(alice)   etape(attaquants)   vie(alice, 20)   vie(bob, 20)

objet(12, alice, champ)   nom(12, "Aerial Responder")   type(12, "Creature")
stats_imprimees(12, 2, 3)   arrive_au_tour(12, 4)
mot_cle_imprime(12, "Flying")   mot_cle_imprime(12, "Vigilance")   mot_cle_imprime(12, "Lifelink")

objet(30, bob, champ)   type(30, "Creature")   stats_imprimees(30, 2, 2)   arrive_au_tour(30, 2)

objet(31, bob, champ)   type(31, "Creature")   stats_imprimees(31, 1, 4)   arrive_au_tour(31, 3)
mot_cle_imprime(31, "Reach")
```

Le Secoureur n'a **aucune règle propre**. Tout ce qui suit vient de ses mots-clés, qui viennent eux-mêmes des données Scryfall.

### Les règles

```
% ───── Caractéristiques courantes (faits déduits) ─────
mc_imprime   @ mot_cle_imprime(O, M) ==> a_mot_cle(O, M);;
mc_effet     @ effet_mot_cle(O, M)   ==> a_mot_cle(O, M);;
mc_unique    @ a_mot_cle(O, M) \ a_mot_cle(O, M) <=> true;;          % pas de doublon

stats_base   @ stats_imprimees(O, F, E) ==> stats(O, F, E);;
compteurs    @ compteur(O, "+1/+1", N) ==> bonus(O, N, N, permanent);;
appliquer    @ bonus(O, DF, DE, _), stats(O, F, E) ==> ... ;;          % voir point ouvert 11.5

mal_invoc    @ arrive_au_tour(O, T), tour(T) ==> mal_d_invocation(O);;
celerite     @ a_mot_cle(O, "Haste") \ mal_d_invocation(O) <=> true;;

% ───── Déclarer un attaquant ─────
att_mal      @ mal_d_invocation(O) \ demande_attaque(_, O, _) <=> refuser("mal_d_invocation");;
att_engage   @ engage(O) \ demande_attaque(_, O, _) <=> refuser("attaquant_engage");;
att_def      @ a_mot_cle(O, "Defender") \ demande_attaque(_, O, _) <=> refuser("attaquant_defenseur");;
att_ok       @ objet(O, J, champ), type(O, "Creature"), joueur_actif(J) \ demande_attaque(J, O, C)
                 <=> attaque(O, C), a_engager(O);;
att_defaut   @ demande_attaque(_, _, _) <=> refuser("attaquant_invalide");;

% vigilance : l'attaquant ne s'engage pas
vigilance    @ a_mot_cle(O, "Vigilance") \ a_engager(O) <=> true;;
engager      @ a_engager(O) <=> engage(O), op.noter("engager", O);;

% ───── Déclarer un bloqueur ─────
blq_engage    @ engage(B) \ demande_blocage(B, _) <=> refuser("bloqueur_engage");;
blq_pas_crea  @ ...                                                   % bloqueur = créature en jeu du défenseur
blq_vol_ok    @ a_mot_cle(A, "Flying"), a_mot_cle(B, "Flying") \ demande_blocage(B, A) <=> bloque(B, A);;
blq_portee_ok @ a_mot_cle(A, "Flying"), a_mot_cle(B, "Reach")  \ demande_blocage(B, A) <=> bloque(B, A);;
blq_vol_refus @ a_mot_cle(A, "Flying") \ demande_blocage(B, A) <=> refuser("bloqueur_vol");;
blq_ok        @ demande_blocage(B, A) <=> bloque(B, A);;

% fin des blocages : un attaquant sans bloqueur est « non bloqué »
non_bloque_1 @ fin_bloqueurs, attaque(A, _) ==> non_bloque(A);;
non_bloque_2 @ bloque(_, A) \ non_bloque(A) <=> true;;

% ───── Dégâts de combat ─────
degats_nb    @ etape(degats), non_bloque(A), attaque(A, P), stats(A, F, _) ==> degats(A, P, F);;
degats_j     @ degats(S, P, N), vie(P, V) <=> vie(P, V - N), evt_degats(S, P, N),
                 op.noter("degats_joueur", S, P, N);;

% lien de vie : le contrôleur de la source gagne autant de points de vie
lien_de_vie  @ a_mot_cle(S, "Lifelink"), objet(S, J, _) \ evt_degats(S, _, N) <=> gain_vie(J, N, S);;
gain         @ gain_vie(J, N, S), vie(J, V) <=> vie(J, V + N), op.noter("lien_de_vie", S, J, N);;
```

### Ce qui se passe, étape par étape

**Alice attaque Bob avec le Secoureur** → le C++ ajoute `demande_attaque(alice, 12, bob)`.

| Règle | Pourquoi | Résultat |
|---|---|---|
| `att_mal` | pas de `mal_d_invocation(12)` : il est arrivé au tour 4 | ne s'applique pas |
| `att_engage` | pas de `engage(12)` | ne s'applique pas |
| `att_ok` | objet en jeu, créature, joueur actif | `attaque(12, bob)` et `a_engager(12)` |
| `vigilance` | `a_mot_cle(12, "Vigilance")` | `a_engager(12)` est retiré : **le Secoureur reste dégagé** |

**Bob bloque avec l'Ours** → `demande_blocage(30, 12)`.

| Règle | Pourquoi | Résultat |
|---|---|---|
| `blq_vol_ok`, `blq_portee_ok` | l'Ours n'a ni le vol ni la portée | ne s'appliquent pas |
| `blq_vol_refus` | le Secoureur a le vol | **refus « bloqueur_vol »** : le store est jeté, l'`Etat` ne change pas |

**Bob bloque plutôt avec l'Araignée** → `demande_blocage(31, 12)` → `blq_portee_ok` → `bloque(31, 12)`.

**S'il n'y a pas de blocage, à l'étape des dégâts :**

1. `non_bloque_1` → `non_bloque(12)` (aucun `bloque(_, 12)` ne le retire).
2. `degats_nb` → `degats(12, bob, 2)`.
3. `degats_j` → `vie(bob, 18)` et `evt_degats(12, bob, 2)`.
4. `lien_de_vie` → `gain_vie(alice, 2, 12)`, puis `gain` → `vie(alice, 22)`.

À la fin, l'extraction relit les faits de base (`vie`, `engage`, `attaque`, `bloque`…) dans l'`Etat`.

---

## 9. Exemple : un bonus pour les créatures volantes

« Les créatures volantes que vous contrôlez gagnent +1/+1 » devient **une seule règle** :

```
seigneur_vol @ nom(S, "<carte>"), objet(S, J, champ), objet(O, J, champ), a_mot_cle(O, "Flying")
                 ==> bonus(O, 1, 1, source(S));;
```

- Si une créature **gagne** le vol (Ailier soudé), elle a `a_mot_cle(O, "Flying")`, donc elle reçoit le bonus.
- Si elle **perd** le vol, ou si la carte source **quitte le jeu**, le bonus n'est plus produit à la projection suivante : il disparaît tout seul.

Aujourd'hui, cette règle demanderait du code C++ dans `Tools.cpp`, parce que le store CHR ne connaît pas le vol.

---

## 10. Modèles écartés

| Modèle | Principe | Pourquoi il est écarté |
|---|---|---|
| **Un store par événement** (actuel) | Store neuf pour chaque événement, la boucle C++ `stabiliser` enchaîne | CHR++ n'enchaîne rien, il ne fait que filtrer |
| **Double écriture** | Les règles appellent `op.*` (C++) **et** mettent à jour le store | Chaque changement est écrit deux fois, donc risque d'oubli |
| **Tout l'état en CHR++** | Un store unique pour toute la partie ; l'`Etat` C++ disparaît | Les faits déduits ne se retirent pas tout seuls (CHR est en chaînage avant) ; le store n'a pas d'ordre ; tout le reste du code (backend, console, tests) lit l'`Etat` : c'est une réécriture complète |

Le modèle retenu garde les avantages du dernier pendant l'enchaînement, et se resynchronise avec l'`Etat` à chaque décision d'un joueur.

---

## 11. Points ouverts

1. **Relire le store depuis le C++ : vérifié, c'est possible.** Pour chaque contrainte, `chrppc` génère dans la classe du store un accès public : `get_carte_store()`, `get_evt_store()`… (voir `moteur/build/chr/ReglesREACTIONS.hh`), et `chr_store_begin()` pour parcourir tous les stores. L'extraction est donc une simple fonction C++ :

   ```cpp
   for (auto it = store->get_objet_store().begin(); !it.at_end(); ++it) {
       if (!it.alive()) continue;         // contrainte déjà retirée par une règle
       const auto& c = *it;               // tuple : (numéro interne, arg1, arg2, …)
       int id = *std::get<1>(c);          // `*` donne la valeur de la variable CHR
       ...
   }
   ```

   Testé sur le store `REACTIONS` du moteur actuel. À savoir :
   - **l'ordre n'est pas garanti** (les contraintes sortent dans l'ordre inverse de leur ajout) : l'ordre doit être porté par des numéros de position (point 3) ;
   - **il faut tester `it.alive()`**, pour ignorer les contraintes déjà retirées ;
   - seules les contraintes que `chrppc` garde en mémoire sont lisibles : vérifier la mention `persistent` dans l'en-tête généré pour chaque contrainte exportée ;
   - il faut compiler en C++20, et passer les chaînes en `std::string("…")` quand on ajoute une contrainte depuis le C++.

   Solution de repli si une contrainte n'était pas lisible : à la fin, ajouter une contrainte `exporter`, et des règles comme `exporter, objet(O, J, Z) ==> sortie.objet(O, J, Z)` qui recopient chaque fait de base dans un nouvel `Etat`.
2. **Ne rien perdre à l'aller-retour.** Tout ce qui n'est pas projeté puis relu disparaît, sans erreur visible. Il faut un **test d'aller-retour** : projeter un état, l'extraire sans appliquer de règle, et vérifier qu'on retrouve exactement le même état.
3. **L'ordre.** Bibliothèque, pile, horodatage des effets et ordre des déclencheurs doivent être codés par des numéros de position, et relus dans le même ordre.
4. **Les faits déduits pendant un enchaînement.** Si une créature perd le vol au milieu d'un enchaînement, `a_mot_cle(O, "Flying")` doit disparaître. Il faut que les règles qui changent un fait de base retirent et recalculent les faits déduits de l'objet touché.
5. **Le calcul des stats.** La règle `appliquer` ne peut pas simplement ajouter le bonus à `stats` en le consommant, sinon un même bonus serait compté ou perdu selon l'ordre d'arrivée des faits. Il faut fixer une méthode : par exemple, calculer `stats` une seule fois, après avoir posé tous les bonus, ou utiliser une fonction C++ qui fait la somme. Pour aller plus loin, la règle 613 (l'ordre des couches d'effets) est la partie la plus difficile à exprimer : à garder pour la fin.
6. **Les conventions de négation.** Le schéma « exceptions, puis refus par défaut » et les contraintes « à retirer si… » couvrent la plupart des cas. Il faut les appliquer partout de la même façon.
7. **Où s'arrête l'enchaînement.** Il faut un fait clair qui dit « une décision est attendue » (priorité, choix, déclaration), pour savoir quand extraire l'état.
8. **Le coût de la projection.** Chaque demande, même refusée tout de suite, commence par une projection complète : environ 80 objets, soit autour de 1 000 contraintes au plus. Les règles étant compilées en C++, c'est probablement moins d'une milliseconde, à comparer aux quelques millisecondes d'une requête HTTP. **À mesurer dans le premier prototype.** Si besoin :
   - **projeter par étapes** : d'abord les faits globaux (`joueur_actif`, `etape`, `priorite`) et la demande, puis les objets seulement si rien n'a été refusé. Un « ce n'est pas ton tour » coûterait alors quelques contraintes ;
   - **ne projeter que l'utile** : le contenu de la bibliothèque est caché et presque jamais consulté, sa taille suffit.

   **Le vrai point sensible est l'affichage du front.** À chaque rafraîchissement, le backend calcule pour chaque carte si elle est jouable (`manaManquant`, `energieManquante`, `xMaximum` dans `carteJson`), pour griser les boutons. Une projection par carte ferait des dizaines de projections par affichage. Il faut soit poser toutes ces questions dans un seul store (une demande `actions_possibles` à laquelle les règles répondent pour toutes les cartes), soit garder ces calculs d'affichage en C++ : ils ne décident rien, c'est l'arbitre qui tranche quand le joueur agit vraiment.

---

## 12. Plan de migration

`ArbitreChr` délègue déjà à `ArbitreBasique` quand aucune règle CHR ne décide. On peut donc migrer **une règle à la fois**, en gardant le jeu jouable à chaque étape.

1. **Projection et extraction** des objets (id, zone, contrôleur, compteurs), avec le test d'aller-retour, en lisant le store directement depuis le C++ (point ouvert n° 1). Mesurer le coût d'une projection (point ouvert n° 8).
2. **Les blocages** : vol, portée, menace, défenseur. Petit, entièrement déclaratif, facile à tester.
3. **Les attaques** : mal d'invocation, célérité, vigilance, défenseur.
4. **Les dégâts de combat** : piétinement, contact mortel, lien de vie, initiative.
5. **Poser un terrain, lancer un sort** : phase, pile vide, coût.
6. **Les caractéristiques courantes** : compteurs, bonus, mots-clés obtenus, puis les capacités statiques.
7. **Les déclencheurs et les effets** : remplacer la boucle `stabiliser` par l'enchaînement dans le store.
8. **Les actions d'état** : morts, défaite, légendes, jetons hors du champ de bataille.

À chaque étape, la règle correspondante est retirée d'`ArbitreBasique.cpp`.

---

## 13. Correspondance ancien → nouveau

| Aujourd'hui | Demain |
|---|---|
| `ArbitreBasique::valider` (C++) | Règles CHR sur `demande_...(...)` |
| `Executeur` + `Operation` modifient l'`Etat` | Les règles modifient le store ; l'`Etat` est relu à la fin |
| `Partie::stabiliser` enchaîne les événements | CHR++ enchaîne dans le store ; `stabiliser` projette puis extrait |
| `a_un_mot_cle(etat, O, "Flying")` (`Tools.cpp`) | Fait déduit `a_mot_cle(O, "Flying")` |
| `force_courante(...)` (`Tools.cpp`) | Fait déduit `stats(O, F, E)` |
| `carte(id, contrôleur, nom)` seulement | Projection complète : `objet`, `nom`, `type`, `mot_cle_imprime`, `compteur`, `vie`… |
| `evt(genre, joueur, objet)` avec un genre entier (`kEvtCompteur`…) | Une contrainte par événement : `evt_compteur(O, N)`, `evt_degats(S, P, N)`… |
| Store détruit après chaque événement | Store détruit après chaque **action** du joueur |
| Règles propres à une carte, reconnues par le nom | Inchangé : `nom(C, "Animation Module")` dans la tête de la règle |
| Journal, explications, hasard (C++) | Inchangés : appelés depuis les règles |
