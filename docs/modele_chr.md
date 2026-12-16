# Nouveau modèle du moteur : les règles en CHR++

Ce document décrit **ce que fait** le nouveau moteur, et pourquoi. Il s'adresse aussi à quelqu'un qui connaît le moteur v1, archivé dans `archive/moteur_v1/` (résumé dans `archive/moteur_v1/docs/recap_classes_moteur.md`). **Comment** il est écrit (dossiers, fichiers, types C++, codes entiers) : voir `architecture_moteur.md`.

> Statut : modèle retenu. Le nouveau moteur est construit à part, dans `moteur/`, selon `architecture_moteur.md` (en attente de validation). Les exemples des §7 et §8 ont été compilés avec `chrppc` 1.90 et exécutés : ils donnent les résultats décrits.

## Sommaire

1. [En une phrase](#1-en-une-phrase)
2. [Le moteur v1 et ses limites](#2-le-moteur-v1-et-ses-limites)
3. [Le nouveau modèle : une transaction par action](#3-le-nouveau-modèle--une-transaction-par-action)
4. [Qui fait quoi : C++ et CHR++](#4-qui-fait-quoi--c-et-chr)
5. [Les faits du store](#5-les-faits-du-store)
6. [Écrire une règle](#6-écrire-une-règle)
7. [Exemple : la règle du vol](#7-exemple--la-règle-du-vol)
8. [Exemple complet : le Secoureur aérien](#8-exemple-complet--le-secoureur-aérien)
9. [Exemple : un bonus pour les créatures volantes](#9-exemple--un-bonus-pour-les-créatures-volantes)
10. [Modèles écartés](#10-modèles-écartés)
11. [Points ouverts](#11-points-ouverts)
12. [Construire le nouveau moteur](#12-construire-le-nouveau-moteur)
13. [Correspondance ancien → nouveau](#13-correspondance-ancien--nouveau)

---

## 1. En une phrase

À chaque action d'un joueur, l'état de la partie (`Etat`, en C++) est **projeté** en faits dans un store CHR++ neuf. Les règles CHR++ valident l'action et **enchaînent tous ses effets dans ce store**. À la fin, l'`Etat` est **relu** depuis le store. Le C++ conserve la partie entre deux décisions des joueurs ; CHR++ applique toutes les règles du jeu.

---

## 2. Le moteur v1 et ses limites

### Comment marche le moteur v1 (`archive/moteur_v1/`)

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
2. **Les règles sont dispersées.** L'effet du vol est dans `regles/Tools.cpp:283` (`peut_bloquer`), appelé depuis `src/ArbitreBasique.cpp:337`. La vigilance est dans `src/ArbitreBasique.cpp:675`, le lien de vie à la ligne 702… Il n'y a pas d'endroit unique où lire les règles.
3. **CHR++ n'enchaîne rien.** C'est la boucle C++ `stabiliser` qui enchaîne les événements ; chaque store ne fait que filtrer un événement. L'intérêt de CHR, des effets qui s'enchaînent dans un store qui se remplit, est perdu.
4. **On raisonne sur des chaînes.** Les mots-clés (`"Flying"`), les types (`"Creature"`), les compteurs (`"+1/+1"`) et les noms de cartes sont comparés comme du texte, partout dans le code.

---

## 3. Le nouveau modèle : une transaction par action

```
le joueur agit (lancer un sort, déclarer des attaquants, répondre à un choix…)
   │
   ▼
PROJETER    Etat ──► store neuf
   │        tous les faits de base : objets, zones, mots-clés imprimés, compteurs, effets, joueurs, tour…
   │        + EN DERNIER, la demande du joueur : demande_attaque(0, 12, 1)   (joueur 0 attaque le joueur 1 avec l'objet 12)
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

- **le journal** : `journal.ajouter(...)` ajoute une ligne, avec sa cause. Les explications restent donc intactes ;
- **le hasard** : un mélange ou un tirage (`hasard.tirer(…)`), pour garder des parties rejouables avec la même graine.

---

## 4. Qui fait quoi : C++ et CHR++

| C++ | CHR++ |
|---|---|
| `Etat` : conserver la partie entre deux décisions | **Toutes les règles du jeu** |
| Projeter l'`Etat` en faits, relire le store en `Etat` | Légalité des actions : poser un terrain, lancer un sort, attaquer, bloquer… |
| `Partie` : attendre la décision suivante, la priorité | Effet des mots-clés : vol, vigilance, lien de vie, piétinement… |
| Parser le texte des cartes (`Capacite`, `Cout`, `Ciblage`) | Caractéristiques courantes : force, endurance, mots-clés obtenus |
| Charger les cartes (SQLite), l'API (Drogon), la console | Déclencheurs, résolution des effets, actions d'état |
| Journal, explications (`textes/`), hasard | Règles propres à une carte (Module d'animation…) |

Le **parser** garde son rôle : il transforme le texte en informations structurées (mots-clés, capacités, coûts, déclencheurs), sous forme de **codes entiers**, une fois, au chargement de la carte. Au lieu que le C++ s'en serve pour décider, la projection les écrit en faits. **Le parser décrit les cartes, CHR++ décide.**

---

## 5. Les faits du store

### Conventions

- **Tout est entier.** Les joueurs sont 0 et 1, les objets ont un numéro (id), et les zones, étapes, types, mots-clés et couleurs sont des **codes** aux noms lisibles (`zone_champ_de_bataille`, `etape_attaquants`, `type_creature`, `mot_cle_vol`, `couleur_blanc`), rangés par famille dans `moteur/codes/` (voir `architecture_moteur.md` §5). Les textes (« Flying », « +1/+1 », « Aerial Responder ») ne servent qu'à l'interface : ils sont traduits en codes au chargement des cartes, et les codes sont retraduits en texte pour l'affichage.
- **Un objet est identifié par son id**, jamais par son nom. Deux Secoureurs aériens ou trois Servo en jeu sont des objets différents. La carte d'un objet est donnée par son **numéro de collection** (`carte(12, 2)` : l'objet 12 est la carte n° 2 de Kaladesh, Aerial Responder). C'est ce numéro que testent les règles propres à une carte.
- **Une demande et un événement sont deux choses différentes** : `demande_attaque(...)` est ce que le joueur veut faire (et peut être refusé) ; `attaque(...)` ou `evt_...(...)` est ce qui s'est passé.

### Faits de base : projetés depuis l'`Etat`, relus à la fin

Ce sont les seuls faits qui font l'aller-retour avec l'`Etat` (liste complète : `architecture_moteur.md` §8).

```
% partie (joueur 0 = Alice, joueur 1 = Bob)
tour(5)                 joueur_actif(0)          etape(etape_attaquants)
attente(0, decision_priorite)   terrains_joues(0, 0)   % qui doit décider, et quoi
vie(0, 20)              energie(0, 3)            mana(0, couleur_blanc, 2)

% un objet
objet(12, 0, zone_champ_de_bataille)                    % id, contrôleur, zone
position(12, 0)                         % rang dans la zone
arrive_au_tour(12, 4)
engage(12)                              % seulement s'il est engagé
compteur(12, 1, 1, 1)                   % un compteur « +1 en force, +1 en endurance »
effet_mot_cle(12, mot_cle_vigilance)           % donné par un autre effet
bonus(12, 2, 2, duree_fin_du_tour)             % un sort : +2/+2 jusqu'à la fin du tour

% sa carte : projetée, jamais relue (une carte ne change pas)
carte(12, 2)                            % numéro de collection : Aerial Responder
type(12, type_creature)
stats_imprimees(12, 2, 3)               % force, endurance imprimées
mot_cle_imprime(12, mot_cle_vol)
```

Un **compteur** est décrit par ce qu'il change : `compteur(O, force, endurance, nombre)`. Le calcul de la force n'a pas besoin de savoir ce qu'est un « +1/+1 » ; seule l'interface l'écrit ainsi.

L'**ordre** (bibliothèque, pile, horodatage des effets) est codé avec des numéros de position, par exemple `position(40, 3)`, et relu dans le même ordre.

### Faits déduits : calculés par les règles, jamais relus

```
a_mot_cle(12, mot_cle_vol)          % mot-clé imprimé OU obtenu
stats(12, 5, 6)              % force et endurance courantes
mal_d_invocation(12)
```

**Toutes les règles de jeu ne lisent que les faits déduits.** Ainsi, l'effet du vol est écrit une seule fois, quelle que soit l'origine du mot-clé : imprimé sur la carte, donné par un Équipement, par l'Ailier soudé…

### Pourquoi séparer « de base » et « déduit » ?

On pourrait se dire « un compteur +1/+1, on ajoute 1 à la force, et c'est tout ». Ça ne marche pas pour les effets temporaires ou conditionnels :

- un +2/+2 **jusqu'à la fin du tour** : à la fin du tour, il faudrait savoir quoi retirer ;
- « les autres créatures que vous contrôlez gagnent +1/+1 » : si la carte source meurt, il faut retirer le bonus à toutes les créatures ; une créature qui arrive après doit le recevoir ;
- un compteur +1/+1 et un compteur -1/-1 s'annulent (règle 704.5q : `compteur(O, 1, 1, N)` et `compteur(O, -1, -1, M)`) ; certaines cartes ajoutent un compteur de chaque genre déjà présent : il faut connaître les compteurs, pas seulement le total.

En gardant les **causes** (faits de base) et en recalculant le **résultat** (faits déduits), il n'y a jamais rien à défaire : un effet terminé n'est plus projeté, et la force recalculée redescend toute seule.

---

## 6. Écrire une règle

### Rappel de syntaxe

```
nom @ têtes_gardées \ têtes_retirées <=> garde | corps;;     % simpagation : retire la partie droite
nom @ têtes <=> garde | corps;;                              % simplification : retire toutes les têtes
nom @ têtes ==> garde | corps;;                              % propagation : ne retire rien
```

- La **garde** est une expression C++ (`N > 0`, `F > 2`…). Elle **ne peut pas** tester la présence d'une contrainte dans le store : une condition comme « l'objet a le vol » doit être dans les **têtes**, pas dans la garde.
- Les règles sont essayées **dans l'ordre du fichier**. C'est ce qui permet d'exprimer les exceptions.

### Le schéma « exceptions, puis refus par défaut »

CHR n'a pas de négation simple : on ne peut pas écrire « si B n'a **pas** le vol ». On décrit donc :

1. les cas **refusés** pour une raison précise ;
2. les cas **autorisés** ;
3. en dernier, un **refus par défaut** pour tout ce qui reste.

Une demande consommée par une règle n'est plus vue par les suivantes. Chaque refus porte un **code** (`blocage_vol_impossible` produit `refus(refus_bloqueur_vol, 0)`), que l'interface traduit en phrase pour expliquer le refus au joueur.

La demande doit arriver **après** tous les faits : une règle ne se déclenche que lorsque sa contrainte active arrive. C'est vérifié : une demande ajoutée avant les mots-clés est acceptée à tort.

### Une contrainte « à retirer si… »

Autre façon d'exprimer une exception : poser une contrainte, et la faire retirer par une règle placée **avant** celle qui l'utilise.

```
mal_invoc    @ arrive_au_tour(O, T), tour(T) ==> mal_d_invocation(O);;
celerite     @ a_mot_cle(O, mot_cle_celerite) \ mal_d_invocation(O) <=> true;;    % la célérité annule le mal d'invocation
```

---

## 7. Exemple : la règle du vol

Le vol ne limite pas l'attaque : n'importe quelle créature peut attaquer. Il limite **qui peut bloquer** : une créature avec le vol ne peut être bloquée que par une créature avec le vol ou la portée.

Le joueur demande `demande_blocage(B, A)` : « B bloque A ».

```
% le bloqueur a le vol ou la portée : il peut bloquer une créature volante
blocage_vol_par_vol    @ a_mot_cle(A, mot_cle_vol), a_mot_cle(B, mot_cle_vol)    \ demande_blocage(B, A) <=> bloque(B, A);;
blocage_vol_par_portee @ a_mot_cle(A, mot_cle_vol), a_mot_cle(B, mot_cle_portee) \ demande_blocage(B, A) <=> bloque(B, A);;
% A vole et aucune des deux règles au-dessus n'a accepté B : refus
blocage_vol_impossible @ a_mot_cle(A, mot_cle_vol) \ demande_blocage(B, A) <=> refus(refus_bloqueur_vol, 0);;
% A ne vole pas : cas général
blocage_accepte        @ demande_blocage(B, A) <=> bloque(B, A);;
```

Dans la version complète, les vérifications communes passent **avant** ces règles : le bloqueur est-il engagé, est-ce une créature en jeu du défenseur… (voir l'exemple suivant).

Comparaison avec le moteur v1, qui fait la même chose en C++, en comparant des chaînes :

```cpp
// archive/moteur_v1/regles/Tools.cpp:283, appelé depuis src/ArbitreBasique.cpp:337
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
tour(5)   joueur_actif(0)   etape(etape_attaquants)   vie(0, 20)   vie(1, 20)

objet(12, 0, zone_champ_de_bataille)   carte(12, 2)   type(12, type_creature)
stats_imprimees(12, 2, 3)   arrive_au_tour(12, 4)
mot_cle_imprime(12, mot_cle_vol)   mot_cle_imprime(12, mot_cle_vigilance)   mot_cle_imprime(12, mot_cle_lien_de_vie)

objet(30, 1, zone_champ_de_bataille)   type(30, type_creature)   stats_imprimees(30, 2, 2)   arrive_au_tour(30, 2)

objet(31, 1, zone_champ_de_bataille)   type(31, type_creature)   stats_imprimees(31, 1, 4)   arrive_au_tour(31, 3)
mot_cle_imprime(31, mot_cle_portee)

deduire(12)   deduire(30)   deduire(31)      % fin de la projection : calculer les faits déduits
```

Le Secoureur n'a **aucune règle propre**. Tout ce qui suit vient de ses mots-clés, qui viennent eux-mêmes des données Scryfall.

### Les règles

```
% ───── Caractéristiques courantes (faits déduits, voir architecture_moteur.md §9) ─────
stats_de_base              @ deduire(O), stats_imprimees(O, F, E) ==> stats(O, F, E);;
stats_compteurs            @ deduire(O), compteur(O, F, E, N) ==> ajout_stats(O, N * F, N * E);;
stats_bonus                @ deduire(O), bonus(O, F, E, _) ==> ajout_stats(O, F, E);;
mot_cle_de_base            @ deduire(O), mot_cle_imprime(O, M) ==> a_mot_cle(O, M);;
mot_cle_donne              @ deduire(O), effet_mot_cle(O, M) ==> a_mot_cle(O, M);;
arrive_ce_tour             @ deduire(O), arrive_au_tour(O, T), tour(T) ==> mal_d_invocation(O);;
passer_aux_capacites_passives @ deduire(O) <=> true;;
mot_cle_unique             @ a_mot_cle(O, M) \ a_mot_cle(O, M) <=> true;;                          % pas de doublon
stats_ajoutees             @ ajout_stats(O, DF, DE), stats(O, F, E) <=> stats(O, F + DF, E + DE);;
celerite                   @ a_mot_cle(O, mot_cle_celerite) \ mal_d_invocation(O) <=> true;;

% ───── Déclarer un attaquant ─────
attaquant_mal_d_invocation @ mal_d_invocation(O) \ demande_attaque(_, O, _) <=> refus(refus_mal_d_invocation, 0);;
attaquant_deja_engage      @ engage(O) \ demande_attaque(_, O, _) <=> refus(refus_attaquant_engage, 0);;
attaquant_defenseur        @ a_mot_cle(O, mot_cle_defenseur) \ demande_attaque(_, O, _) <=> refus(refus_attaquant_defenseur, 0);;
attaquant_accepte          @ objet(O, J, zone_champ_de_bataille), type(O, type_creature), joueur_actif(J) \ demande_attaque(J, O, C)
                               <=> attaque(O, C), a_engager(O);;
attaquant_invalide         @ demande_attaque(_, _, _) <=> refus(refus_attaquant_invalide, 0);;

% vigilance : l'attaquant ne s'engage pas
vigilance                  @ a_mot_cle(O, mot_cle_vigilance) \ a_engager(O) <=> true;;
engager                    @ a_engager(O) <=> engage(O), journal.ajouter(evenement_engage, -1, O);;

% ───── Déclarer un bloqueur ─────
bloqueur_deja_engage       @ engage(B) \ demande_blocage(B, _) <=> refus(refus_bloqueur_engage, 0);;
bloqueur_invalide          @ ...                                                   % bloqueur = créature en jeu du défenseur
blocage_vol_par_vol        @ a_mot_cle(A, mot_cle_vol), a_mot_cle(B, mot_cle_vol)    \ demande_blocage(B, A) <=> bloque(B, A);;
blocage_vol_par_portee     @ a_mot_cle(A, mot_cle_vol), a_mot_cle(B, mot_cle_portee) \ demande_blocage(B, A) <=> bloque(B, A);;
blocage_vol_impossible     @ a_mot_cle(A, mot_cle_vol) \ demande_blocage(B, A) <=> refus(refus_bloqueur_vol, 0);;
blocage_accepte            @ demande_blocage(B, A) <=> bloque(B, A);;

% fin des blocages : un attaquant sans bloqueur est « non bloqué »
non_bloque_1               @ fin_bloqueurs, attaque(A, _) ==> non_bloque(A);;
non_bloque_2               @ bloque(_, A) \ non_bloque(A) <=> true;;

% ───── Dégâts de combat ─────
degats_nb                  @ etape(etape_degats), non_bloque(A), attaque(A, P), stats(A, F, _) ==> degats(A, P, F);;
degats_j                   @ degats(S, P, N), vie(P, V) <=> vie(P, V - N),
                               evt_degats(journal.ajouter(evenement_degats_joueur, -1, S, P, N), S, P, N);;

% lien de vie : le contrôleur de la source gagne autant de points de vie ; I (numéro de l'événement) devient la cause
lien_de_vie                @ a_mot_cle(S, mot_cle_lien_de_vie), objet(S, J, _) \ evt_degats(I, S, _, N) <=> gain_vie(I, J, N, S);;
lien_de_vie_gagne          @ gain_vie(I, J, N, S), vie(J, V) <=> vie(J, V + N), journal.ajouter(evenement_lien_de_vie, I, S, J, N);;
```

### Ce qui se passe, étape par étape

**Alice attaque Bob avec le Secoureur** → le C++ ajoute `demande_attaque(0, 12, 1)`.

| Règle | Pourquoi | Résultat |
|---|---|---|
| `attaquant_mal_d_invocation` | pas de `mal_d_invocation(12)` : il est arrivé au tour 4 | ne s'applique pas |
| `attaquant_deja_engage` | pas de `engage(12)` | ne s'applique pas |
| `attaquant_accepte` | objet en jeu, créature, joueur actif | `attaque(12, 1)` et `a_engager(12)` |
| `vigilance` | `a_mot_cle(12, mot_cle_vigilance)` | `a_engager(12)` est retiré : **le Secoureur reste dégagé** |

**Bob bloque avec l'Ours** → `demande_blocage(30, 12)`.

| Règle | Pourquoi | Résultat |
|---|---|---|
| `blocage_vol_par_vol`, `blocage_vol_par_portee` | l'Ours n'a ni le vol ni la portée | ne s'appliquent pas |
| `blocage_vol_impossible` | le Secoureur a le vol | **`refus(refus_bloqueur_vol, 0)`** : le store est jeté, l'`Etat` ne change pas |

**Bob bloque plutôt avec l'Araignée** → `demande_blocage(31, 12)` → `blocage_vol_par_portee` → `bloque(31, 12)`.

**S'il n'y a pas de blocage, à l'étape des dégâts :**

1. `non_bloque_1` → `non_bloque(12)` (aucun `bloque(_, 12)` ne le retire).
2. `degats_nb` → `degats(12, 1, 2)`.
3. `degats_j` → `vie(1, 18)`, l'événement n° 0 du journal, et `evt_degats(0, 12, 1, 2)`.
4. `lien_de_vie` → `gain_vie(0, 0, 2, 12)`, puis `lien_de_vie_gagne` → `vie(0, 22)` et l'événement n° 1, dont la cause est l'événement n° 0.

À la fin, l'extraction relit les faits de base (`vie`, `engage`, `attaque`, `bloque`…) dans l'`Etat`.

---

## 9. Exemple : un bonus pour les créatures volantes

« Les créatures volantes que vous contrôlez gagnent +1/+1 » devient **une seule règle** :

```
seigneur_vol @ deduire(O), carte(S, carte_du_seigneur), objet(S, J, zone_champ_de_bataille), objet(O, J, zone_champ_de_bataille), a_mot_cle(O, mot_cle_vol)
                 ==> ajout_stats(O, 1, 1);;
```

- Si une créature **gagne** le vol (Ailier soudé), elle a `a_mot_cle(O, mot_cle_vol)`, donc elle reçoit le bonus.
- Si elle **perd** le vol, ou si la carte source **quitte le jeu**, ses faits déduits sont recalculés (`recalculer(O)`) et le bonus n'est plus produit : il disparaît tout seul.

Dans le moteur v1, cette règle demandait du code C++ dans `Tools.cpp`, parce que le store CHR ne connaissait pas le vol.

---

## 10. Modèles écartés

| Modèle | Principe | Pourquoi il est écarté |
|---|---|---|
| **Un store par événement** (moteur v1) | Store neuf pour chaque événement, la boucle C++ `stabiliser` enchaîne | CHR++ n'enchaîne rien, il ne fait que filtrer |
| **Double écriture** | Les règles appellent des fonctions C++ qui modifient l'`Etat` **et** mettent à jour le store | Chaque changement est écrit deux fois, donc risque d'oubli |
| **Tout l'état en CHR++** | Un store unique pour toute la partie ; l'`Etat` C++ disparaît | Les faits déduits ne se retirent pas tout seuls (CHR est en chaînage avant) ; le store n'a pas d'ordre ; tout le reste du code (backend, console, tests) lit l'`Etat` : c'est une réécriture complète |

Le modèle retenu garde les avantages du dernier pendant l'enchaînement, et se resynchronise avec l'`Etat` à chaque décision d'un joueur.

---

## 11. Points ouverts

1. **Relire le store depuis le C++ : résolu.** À la fin de l'enchaînement, le C++ ajoute une contrainte `relire()`. Les règles du dernier fichier (`99_relire.chrpp`) recopient chaque fait de base vers un objet C++ en appelant des fonctions simples :

   ```
   relire_vie      @ relire(), vie(J, V) ==> relecture.vie(J, V);;
   relire_objet    @ relire(), objet(O, J, Z) ==> relecture.objet(O, J, Z);;
   relecture_finie @ relire() <=> true;;
   ```

   C'est testé, en C++17. Cette solution évite de parcourir le store depuis le C++, ce qui demanderait des itérateurs et `std::get` sur les contraintes (notions que le projet n'utilise pas) et le C++20. À savoir : l'**ordre** dans lequel les faits sont recopiés n'est pas garanti, et l'ordre doit donc être porté par des numéros de position (point 3).
2. **Ne rien perdre à l'aller-retour.** Tout ce qui n'est pas projeté puis relu disparaît, sans erreur visible. Il faut un **test d'aller-retour** : projeter un état, l'extraire sans appliquer de règle, et vérifier qu'on retrouve exactement le même état.
3. **L'ordre.** Bibliothèque, pile, horodatage des effets et ordre des déclencheurs doivent être codés par des numéros de position, et relus dans le même ordre.
4. **Les faits déduits pendant un enchaînement : résolu.** Si une créature perd le vol au milieu d'un enchaînement, `a_mot_cle(O, mot_cle_vol)` doit disparaître. Solution testée : les faits déduits ne se calculent qu'à partir de `deduire(O)`, et une règle qui change un fait de base ajoute `recalculer(O)`, qui efface les faits déduits de l'objet puis les recalcule (`architecture_moteur.md` §9).
5. **Le calcul des stats : résolu.** Chaque cause (compteur, bonus) produit un `ajout_stats(O, DF, DE)` que la règle `ajouter` consomme une seule fois : `ajout_stats(O, DF, DE), stats(O, F, E) <=> stats(O, F + DF, E + DE)`. Un ajout qui arrive avant `stats` attend dans le store. Avec `recalculer(O)`, rien n'est compté deux fois quand un compteur est ajouté en cours d'enchaînement (testé). La règle 613 (l'ordre des couches d'effets) reste hors du périmètre (`README.md`).
6. **Les conventions de négation.** Le schéma « exceptions, puis refus par défaut » et les contraintes « à retirer si… » couvrent la plupart des cas. Il faut les appliquer partout de la même façon.
7. **Où s'arrête l'enchaînement : résolu.** CHR s'arrête de lui-même quand plus aucune règle ne s'applique. Les règles laissent alors un fait `attente(J, D)` qui dit qui doit décider, et quoi (priorité, attaquants, bloqueurs, choix). Il est relu dans l'`Etat` avec les autres faits de base.
8. **Le coût de la projection.** Chaque demande, même refusée tout de suite, commence par une projection complète : environ 80 objets, soit autour de 1 000 contraintes au plus. Les règles étant compilées en C++, c'est probablement moins d'une milliseconde, à comparer aux quelques millisecondes d'une requête HTTP. **À mesurer dans le premier prototype.** Si besoin :
   - **projeter par étapes** : d'abord les faits globaux (`joueur_actif`, `etape`, `attente`) et la demande, puis les objets seulement si rien n'a été refusé. Un « ce n'est pas ton tour » coûterait alors quelques contraintes ;
   - **ne projeter que l'utile** : une carte de la bibliothèque est cachée ; ses faits de carte (types, mots-clés) ne sont utiles qu'une fois piochée. L'objet, sa position et son propriétaire suffisent.

   **Le vrai point sensible est l'affichage du front.** À chaque rafraîchissement, le backend calcule pour chaque carte si elle est jouable (`manaManquant`, `energieManquante`, `xMaximum` dans `carteJson`), pour griser les boutons. Une projection par carte ferait des dizaines de projections par affichage. Il faut soit poser toutes ces questions dans un seul store (une demande `actions_possibles` à laquelle les règles répondent pour toutes les cartes), soit garder ces calculs d'affichage en C++ : ils ne décident rien, ce sont les règles qui tranchent quand le joueur agit vraiment.
9. **Les noms qui commencent par `not`.** `chrppc` lit `not` comme la négation, même au début d'un nom : `journal.noter(…)` ne compile pas. Le journal s'appelle donc avec `journal.ajouter(…)`.

---

## 12. Construire le nouveau moteur

Le nouveau moteur n'est **pas** une transformation de l'ancien : il est écrit à part, dans `moteur/`, en reprenant ce qui ne décide rien (l'`Etat`, la lecture des cartes, le journal, les textes). L'ancien moteur est archivé dans `archive/moteur_v1/`, et le backend continue de l'utiliser : le jeu reste jouable pendant la construction.

Quand le nouveau moteur sait jouer une partie simple (tour, terrains, sorts de créature, combat, actions d'état), le backend **bascule** dessus. Ensuite viennent les capacités, les mécaniques de Kaladesh et les cartes.

Les étapes, les fichiers et ce qui est repris de l'ancien moteur sont détaillés dans `architecture_moteur.md` (§10 et §12). Pour traduire une règle, on la retrouve dans l'ancien moteur grâce au tableau « Qui fait quoi » de `archive/moteur_v1/README.md`.

---

## 13. Correspondance ancien → nouveau

| Moteur v1 (`archive/moteur_v1/`) | Nouveau moteur (`moteur/`) |
|---|---|
| `ArbitreBasique::valider` (C++) | Règles CHR sur `demande_...(...)` |
| `Executeur` + `Operation` modifient l'`Etat` | Les règles modifient le store ; l'`Etat` est relu à la fin |
| `Partie::stabiliser` enchaîne les événements | CHR++ enchaîne dans le store ; `Partie::appliquer` projette puis relit |
| `a_un_mot_cle(etat, O, "Flying")` (`Tools.cpp`) | Fait déduit `a_mot_cle(O, mot_cle_vol)` |
| `force_courante(...)` (`Tools.cpp`) | Fait déduit `stats(O, F, E)` |
| `carte(id, contrôleur, nom)` seulement | Projection complète : `objet`, `carte`, `type`, `mot_cle_imprime`, `compteur`, `vie`… |
| `evt(genre, joueur, objet)` avec un genre entier (`kEvtCompteur`…) | Une contrainte par événement, avec son numéro dans le journal : `evt_degats(I, S, P, N)`… |
| Store détruit après chaque événement | Store détruit après chaque **action** du joueur |
| Règles propres à une carte, reconnues par le nom anglais | Reconnues par le numéro de collection : `carte(C, carte_animation_module)` dans la tête de la règle |
| Journal, explications, hasard (C++) | Inchangés : appelés depuis les règles (`journal.ajouter`) |
| Mots-clés, types, compteurs en chaînes (`"Flying"`, `"+1/+1"`) | Codes entiers (`mot_cle_vol`, `compteur(O, 1, 1, N)`) ; le texte n'existe que pour l'interface |
