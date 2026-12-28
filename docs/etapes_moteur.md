# Construire le moteur, étape par étape

Ce document découpe l'ordre de construction (`architecture_moteur.md` §12) en sessions de travail. Chaque session a son prompt, à coller dans une nouvelle conversation Claude Code ouverte dans `Projet_Magic/`.

## Comment s'en servir

1. Ouvrir une nouvelle conversation et coller le prompt de l'étape.
2. Relire ce que Claude a écrit, puis lancer les tests :
   ```
   cmake -S moteur -B moteur/build && cmake --build moteur/build && ctest --test-dir moteur/build
   ```
3. Après la bascule, jouer aussi dans le navigateur le scénario que Claude donne en fin de session.
4. Commiter, puis cocher l'étape dans la liste ci-dessous.

Si une étape ne tient pas dans une session, Claude s'arrête après un morceau terminé et dit ce qui reste. On recolle alors le même prompt, suivi de « reprends où tu t'es arrêté ».

## Consignes (valables pour chaque étape)

Claude lit cette section au début de chaque session.

1. **Périmètre.** Ne créer et ne modifier que des fichiers de `moteur/`. Pour tout autre fichier (`backend/`, `frontend/`, `docs/`, `openapi.yaml`, `docker-compose.yml`, `archive/`…), décrire le changement et attendre mon accord avant de le faire. L'ancien moteur, dans l'historique git, sert seulement à relire les anciennes règles.
2. **Références.** `docs/architecture_moteur.md` donne les dossiers, les fichiers, les noms et les faits (§8). `docs/modele_chr.md` donne le principe. Pour s'en écarter (un fichier, un fait ou un nom en plus ou en moins), le dire et demander avant.
3. **C++.** C++17, et seulement les notions listées au §13 de l'architecture. Pour une autre notion, demander avant.
4. **Entiers.** Des codes `const int` nommés `famille_nom`, dans `codes/`. Aucune chaîne dans l'état ni dans les règles.
5. **Fichiers.** Un fichier par classe ou par thème, nommé d'après son contenu, d'environ 200 lignes au plus. Une fonction fait une chose. Rien que personne n'utilise.
6. **Commentaires.** Seulement s'ils apprennent ce que le code ne dit pas : courts, sans articles. Chaque `.chrpp` commence par son nom en commentaire.
7. **Contrat.** Un champ ajouté à l'`Etat` vient avec son fait de base, sa projection (`store/Projection.cpp`), sa relecture (`regles/99_relire.chrpp` et `store/Relecture.cpp`) et sa ligne dans `test/test_aller_retour.cpp`.
8. **Tests.** Chaque fichier de règles a son `test/test_<thème>.cpp`, et chaque refus a un test qui le provoque. À la fin de la session, la compilation et tous les tests passent.
9. **Ancien moteur.** Pour retrouver une règle, chercher dans `archive/moteur_v1/src/ArbitreBasique.cpp` (`valider` pour les refus, `reagir`, `verifierEtat`, `resoudre`) et dans `archive/moteur_v1/regles/Tools.cpp`. On traduit la règle en CHR++ ; on ne recopie pas le code C++.
10. **Fin de session.** Ne pas commiter. Donner la liste des fichiers créés ou modifiés, le résultat des tests et ce qui reste ouvert. Après la bascule, donner aussi un court scénario à jouer dans le navigateur pour vérifier l'étape.
11. **Backend après la bascule.** Si une route doit être branchée ou changée pour tester l'étape dans le navigateur, présenter le changement (fichiers, JSON) et attendre mon accord. Le frontend ne change pas sans mon accord.
12. **Choix notés.** Chaque choix d'implémentation que les règles officielles ou l'architecture laissaient ouvert (ordre, cas limite, comportement par défaut) est ajouté à `docs/choix_moteur.md` dans la même session : le choix, pourquoi, où.

## Liste des étapes

Avant la bascule (tests seulement) :

- [x] 0.1 Fondations : CMake, `codes/`, `journal/`, `Hasard`
- [x] 0.2 Cartes : lecture de la base et des decks
- [x] 0.3 État et store : projection, relecture, test d'aller-retour
- [x] 0.4 Partie : le chemin d'une action, mesure du coût
- [x] 1 Tour et priorité
- [x] 2.1 Terrains
- [x] 2.2 Mana
- [x] 3.1 Lancer un sort
- [x] 3.2 Résolution et déplacements
- [x] 4.1 Attaque
- [x] 4.2 Blocage
- [x] 4.3 Dégâts
- [x] 4.4 Initiative, piétinement, plusieurs bloqueurs
- [x] 5 Actions d'état et fin de partie

Bascule :

- [x] B.1 Textes de l'interface
- [x] B.2 Le backend passe sur le nouveau moteur (avec mon accord)
- [x] B.3 Sauvegarde rejouée (avec mon accord)

Après la bascule (tests et navigateur) :

- [x] 6.1 Lecture des effets et des cibles
- [x] 6.2 Cibles
- [x] 6.3 Effets
- [x] 6.4 Choix
- [x] 6.5 Jetons
- [x] 7.1 Capacités activées
- [x] 7.2 Capacités déclenchées
- [x] 7.3 Capacités statiques et effets continus
- [x] 7.4 Remplacements
- [x] 8.1 Énergie et fabrication
- [x] 8.2 Véhicules
- [x] 8.3 Équipements et auras
- [x] 8.4 Planeswalkers
- [ ] 9 Mise en place et mulligan
- [x] 10.1 à 10.8 Cartes, fichier par fichier
- [x] Fin : suppression de l'ancien moteur (avec mon accord) ; reste à faire échouer `test_couverture` s'il manque une carte

L'ancien moteur n'est plus dans le dépôt : les chemins `archive/moteur_v1/…` cités dans les prompts se lisent dans l'historique git (`git show 936c887:archive/moteur_v1/README.md`).

---

## Avant la bascule

### 0.1 Fondations

```text
Étape 0.1 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md et docs/modele_chr.md.

Crée les fondations de moteur/ :
- moteur/CMakeLists.txt : bibliothèque magic_core en C++17 ; recollage des fichiers regles/*.chrpp dans l'ordre de leur numéro vers build/regles/Regles.chrpp, puis chrppc sur ce fichier (§9 ; voir archive/moteur_v1/CMakeLists.txt pour l'appel de chrppc et les chemins d'inclusion) ; tests lancés par ctest.
- codes/ : un fichier par famille (§5). Les familles fermées sont complètes dès maintenant : Zones, Etapes (treize étapes), Couleurs, Types (types et sous-types utiles à Kaladesh), MotsCles (ceux de la colonne mots_cles de data/database.sqlite pour le set kld, sauf Fabricate, Crew et Equip, qui deviendront des capacités : §5). Les autres familles n'ont que ce dont cette étape a besoin ; elles grandiront à chaque étape.
- journal/ : Evenement et Journal (ajouter, annulerDepuis).
- partie/Hasard : tirer et melanger, avec std::srand(graine + tirages) avant chaque std::rand (§6).
- regles/00_store.chrpp : ouverture du store avec les paramètres journal et hasard (relecture viendra à l'étape 0.3), pour vérifier dès maintenant la chaîne CMake → chrppc.
- test/Test.hpp/.cpp (verifier), test_hasard.cpp (une copie tire sans changer l'original ; même graine, mêmes tirages), test_journal.cpp, test_store.cpp (le store se crée).

Fini quand : la configuration CMake, la compilation et ctest passent.
```

### 0.2 Cartes

```text
Étape 0.2 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md (§3, §5, §6 cartes/).

Crée la lecture des cartes dans moteur/cartes/ :
- Carte, Deck, Cout et lireCout("{2}{R}"). Carte n'a pas encore de capacités ni d'effets : ils viendront aux étapes 2.2 et 6.1.
- Traduction : texte Scryfall → codes (types de la ligne de type, mots-clés, couleurs).
- Chargement : data/database.sqlite (table Cartes) + resources/deck_N.json → Deck, avec l'API C de SQLite et jsoncpp, comme archive/moteur_v1/io/src/DeckRepository.cpp (même choix de langue pour les textes d'affichage).
- Les champs d'affichage (nom, nomAffiche, typeAffiche, texteAffiche, image) sont lus aussi : le backend en aura besoin à la bascule.
- test_chargement.cpp : les deux decks se chargent ; quelques cartes connues ont les bons types, mots-clés, force, endurance et coût ; lireCout couvre le générique, les couleurs, {X} et un coût vide.

Fini quand : la compilation et ctest passent.
```

### 0.3 État et store

```text
Étape 0.3 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md (§6 à §9) et docs/modele_chr.md (§5, §11).

Crée l'état et le passage vers le store :
- etat/ : Etat, Joueur, Objet et Compteur, avec seulement les champs utiles maintenant : tour, vie, et pour un objet sa carte, son propriétaire, son contrôleur, sa zone, sa position, engagé, arrivé au tour, ses compteurs. Etat::dans(joueur, zone). Les autres champs du §6 viendront avec leur étape.
- store/Projection : Etat → faits de base et faits de carte, une fonction par partie de l'état, puis deduire(O) pour chaque objet.
- store/Relecture : une méthode par fait de base. Elle part de l'Etat d'avant (cartes, noms) et remet à leur valeur par défaut les champs dont le fait peut manquer (§8).
- regles/00_store.chrpp (paramètre relecture, faits de base, un seul refus gardé), 10_caracteristiques.chrpp (deduire, recalculer, a_mot_cle, stats, mal_d_invocation : §9) et 99_relire.chrpp.
- test_aller_retour.cpp : un état où chaque champ a une valeur différente de sa valeur par défaut, projeté puis relu sans qu'aucune règle ne le change, redonne exactement le même état.
- test_caracteristiques.cpp : stats avec compteurs, mot-clé imprimé, mal d'invocation, recalculer après un compteur ajouté en cours d'enchaînement.

Fini quand : le test d'aller-retour et les autres tests passent.
```

### 0.4 Partie

```text
Étape 0.4 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md (§6 actions/ et partie/, §7).

Crée le chemin d'une action :
- actions/Action.hpp, la classe mère (§6).
- partie/Resultat, partie/MiseEnPlace (un objet par carte des decks, bibliothèques mélangées avec Hasard, positions) et partie/Partie (appliquer, essayer, jouer : §7). ciblesPossibles viendra à l'étape 6.2.
- test_partie.cpp, avec une action définie dans le test : un refus ne change pas l'Etat, et le journal ne reçoit que la ligne evenement_refus ; essayer ne change rien à la partie, hasard compris ; même graine, mêmes bibliothèques.
- test_entetes.cpp : un fichier qui inclut partie/, actions/, etat/ et journal/ compile sans le chemin d'inclusion de CHR++ (le backend ne doit jamais voir CHR++).
- Mesure du coût : temps moyen d'un appliquer et d'un essayer, avec les deux decks de resources/. Donne les chiffres dans ton résumé de fin.

Fini quand : les tests passent et le coût est mesuré.
```

### 1 Tour et priorité

```text
Étape 1 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md (§8, §9, §12) et docs/modele_chr.md (§6, §11 point 7).

Fais avancer la partie :
- etat/ et contrat : joueur actif, étape, attente(J, D), passes(N), a_pioche_dans_le_vide(J).
- actions/PasserPriorite et actions/DebutDePartie (lancée par Partie à la création, jamais par un joueur).
- regles/20_tour.chrpp : passage des étapes, dégagement, pioche (sauf le premier joueur au tour 1), nettoyage, tour suivant. Pas de priorité pendant le dégagement ni le nettoyage. Toute pioche passe par une seule règle, que 45_deplacements reprendra à l'étape 3.2.
- regles/21_priorite.chrpp : qui a la priorité, passes, refus « pas ta priorité ». Deux passes de suite font avancer d'une étape. La résolution de la pile viendra à l'étape 3.2.
- regles/22_mise_en_place.chrpp, première partie : chaque joueur pioche 7 cartes et le joueur 0 commence. Le tirage du premier joueur et le mulligan viendront à l'étape 9.
- test_tour.cpp, test_priorite.cpp.

Fini quand : deux passes font avancer d'une étape ; le premier joueur ne pioche pas au tour 1 ; un tour complet donne la main au joueur suivant.
```

### 2.1 Terrains

```text
Étape 2.1 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md et docs/modele_chr.md (§6).

Jouer un terrain :
- etat/ et contrat : terrains_joues(J, N).
- actions/JouerTerrain.
- regles/30_terrains.chrpp : jouer un terrain de sa main, pendant une phase principale de son tour, avec la priorité, une fois par tour. Un code de refus par motif (pas un terrain, pas dans ta main, terrain_deja_joue, terrain_hors_phase…), en reprenant les motifs de l'ancien moteur. Le refus « pile non vide » viendra à l'étape 3.1.
- 20_tour : terrains_joues remis à 0 au début du tour.
- test_terrains.cpp : un test par refus ; un terrain joué arrive sur le champ de bataille.

Fini quand : les tests passent.
```

### 2.2 Mana

```text
Étape 2.2 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md (§6 cartes/).

Produire du mana :
- cartes/Capacite (classe mère) et cartes/CapaciteMana ; Carte reçoit son champ capacites.
- cartes/LectureCapacites, pour les seules capacités de mana : « {T}: Add {G}. », « Add {R} or {G}. »…, et la capacité implicite des terrains de base. Les autres lignes seront lues aux étapes 6 et 7.
- etat/ et contrat : mana(J, Couleur, N).
- actions/ActiverMana (objet, couleur choisie).
- regles/31_mana.chrpp : activer une capacité de mana (engager, ajouter à la réserve), un refus par motif. 20_tour : réserve vidée à chaque changement d'étape.
- test_mana.cpp.

Fini quand : un terrain engagé ajoute son mana ; la réserve se vide en changeant d'étape ; chaque refus a son test.
```

### 3.1 Lancer un sort

```text
Étape 3.1 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md (§6 à §9).

Lancer un sort et le mettre sur la pile :
- etat/ElementPile et contrat : element_pile(...). cible_element viendra à l'étape 6.2.
- actions/LancerSort (objet, X, mode ; les cibles viendront à l'étape 6.2).
- regles/32_couts.chrpp : payer le coût de mana avec la réserve (couleurs, générique, X). Refus mana_insuffisant, avec le mana qui manque en valeur.
- regles/40_sorts.chrpp : moment permis (rituel et permanent : phase principale de son tour, pile vide ; éphémère et flash : dès qu'on a la priorité), sort mis sur la pile, priorité rendue au lanceur.
- 30_terrains : refus quand la pile n'est pas vide.
- test_couts.cpp, test_sorts.cpp.

Fini quand : une créature lancée va sur la pile ; le refus mana_insuffisant donne le bon manque.
```

### 3.2 Résolution et déplacements

```text
Étape 3.2 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md.

Résoudre la pile :
- 21_priorite : quand les deux joueurs passent et que la pile n'est pas vide, le sommet se résout au lieu de changer d'étape.
- regles/42_resolution.chrpp : un permanent arrive sur le champ de bataille ; un éphémère ou un rituel va au cimetière (ses effets viendront à l'étape 6.3).
- regles/45_deplacements.chrpp : changer de zone (position, arrive_au_tour, et en quittant le jeu : dégagé, compteurs et dégâts effacés). Toute règle qui déplace un objet passe par là, y compris la pioche de 20_tour.
- test_resolution.cpp, test_deplacements.cpp.

Fini quand : une créature lancée arrive en jeu avec le mal d'invocation.
```

### 4.1 Attaque

```text
Étape 4.1 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md et docs/modele_chr.md (§7, §8).

Déclarer les attaquants :
- etat/Combat et contrat : attaque(A, J). attaque_planeswalker viendra à l'étape 8.4.
- actions/Lien et actions/DeclarerAttaquants.
- regles/50_attaque.chrpp : le joueur actif déclare ses attaquants à l'étape des attaquants (attente(J, decision_attaquants)) ; mal d'invocation, célérité, défenseur, créature engagée ; les attaquants s'engagent, sauf avec la vigilance. Un refus par motif.
- 20_tour : combat effacé à la fin du combat.
- test_attaque.cpp.

Fini quand : les tests passent.
```

### 4.2 Blocage

```text
Étape 4.2 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md (§9, exemple du blocage) et docs/modele_chr.md (§6, §7).

Déclarer les bloqueurs :
- contrat : bloque(B, A).
- actions/DeclarerBloqueurs.
- regles/51_blocage.chrpp : vol, portée, menace (au moins deux bloqueurs), bloqueur engagé, un bloqueur ne bloque qu'un attaquant. Schéma « exceptions, puis refus par défaut ».
- test_blocage.cpp.

Fini quand : les tests passent.
```

### 4.3 Dégâts

```text
Étape 4.3 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md et docs/modele_chr.md (§8).

Infliger des dégâts :
- contrat : degats_marques(O, N), blesse_par_contact_mortel(O).
- regles/44_degats.chrpp : infliger des dégâts, quelle que soit la source : à une créature (marqués), à un joueur (perte de vie) ; lien de vie, contact mortel. Les sorts qui infligent des dégâts s'en serviront à l'étape 6.3.
- regles/52_degats_de_combat.chrpp : dégâts de combat avec un bloqueur ou aucun. Plusieurs bloqueurs, initiative et piétinement viendront à l'étape 4.4.
- 20_tour : dégâts marqués effacés au nettoyage.
- test_degats.cpp ; test_secoureur_aerien.cpp, qui reprend l'exemple complet de modele_chr.md §8.

Fini quand : l'exemple du Secoureur aérien passe.
```

### 4.4 Initiative, piétinement, plusieurs bloqueurs

```text
Étape 4.4 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md.

Finir les dégâts de combat :
- contrat : repartition(A, B, N).
- actions/RepartirDegats.
- 52_degats_de_combat : plusieurs bloqueurs (l'attaquant répartit ses dégâts : decision_repartition, refus si la répartition n'est pas permise), initiative et double initiative (deux étapes de dégâts), piétinement.
- tests dans test_degats_de_combat.cpp.

Fini quand : les tests passent.
```

### 5 Actions d'état et fin de partie

```text
Étape 5 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md et docs/modele_chr.md.

Terminer une partie :
- contrat : partie_terminee, vainqueur(J), a_perdu(J).
- actions/Abandonner.
- regles/90_actions_d_etat.chrpp : 0 PV ou moins, pioche dans une bibliothèque vide, dégâts mortels, contact mortel, endurance 0 ou moins ; fin de partie. Vérifiées avant que quelqu'un reçoive la priorité. Légendes, auras et loyauté viendront avec leur étape.
- regles/95_refus_par_defaut.chrpp : toute demande restante est refusée.
- test_actions_d_etat.cpp ; test_partie_complete.cpp : une partie jouée par une suite d'actions, jusqu'à la victoire d'un joueur.

Fini quand : une partie simple se joue jusqu'à la victoire.
```

---

## Bascule

### B.1 Textes de l'interface

```text
Étape B.1 du nouveau moteur (dans moteur/ seulement). Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md (§3 textes/, §11). Regarde ce que le backend affiche aujourd'hui (backend/services/JeuService.cc, openapi.yaml), sans rien y changer.

Écris les textes de l'interface :
- textes/NomsDesCodes : le nom de chaque code utile à l'affichage ; compteur (1, 1) → "+1/+1".
- textes/TextesDesRefus : refus → clé pour l'API et phrase pour le joueur. Garde la clé de l'ancien moteur quand elle existe (archive/moteur_v1/src/Libelles.cpp).
- textes/TextesDesEvenements : une phrase par code d'événement.
- textes/Explication : la chaîne des causes d'un événement, en phrases.
- Pour pouvoir vérifier qu'aucun code n'est oublié, ajoute une constante de fin aux familles Refus et Evenements, comme nombre_de_couleurs.
- test_textes.cpp : chaque refus et chaque événement a son texte.

Fini quand : les tests passent.
```

### B.2 Le backend passe sur le nouveau moteur

```text
Étape B.2 : la bascule. Cette étape modifie le backend. Avant de toucher à un fichier hors de moteur/, présente-moi la liste des fichiers à modifier et ce que tu changes dans chacun, puis attends mon accord. Ne touche pas au frontend ; si le front doit changer, dis-le-moi.

Lis d'abord la section « Consignes » de docs/etapes_moteur.md, puis docs/architecture_moteur.md (§11), backend/ (CMakeLists.txt, services/JeuService, controllers/JeuController), openapi.yaml et docker-compose.yml.

- Le backend compile moteur/ au lieu de archive/moteur_v1 (CMake et docker-compose).
- JeuService est réécrit sur Partie, Etat et textes/ ; chaque route construit sa classe d'action. Le JSON d'openapi.yaml reste le même autant que possible.
- Les routes dont l'action n'existe pas encore dans le nouveau moteur (cibles, choisir, piloter, activer-capacite, mulligan, garder-main…) répondent par un refus « pas encore géré », jusqu'à leur étape.
- Les routes de l'ancien moteur qui n'ont pas d'action dans le nouveau (bac à sable, avancer, resoudre, empiler…) : fais-en la liste et propose pour chacune de la retirer, de la refaire avec les actions existantes, ou de répondre « non géré ». Attends mon accord.
- Boutons grisés : Partie::essayer pour chaque carte de la main et chaque capacité (§11).

Fini quand : une partie se joue dans le navigateur (terrains, créatures, combat, victoire). Donne-moi le scénario à jouer.
```

### B.3 Sauvegarde rejouée

```text
Étape B.3. Cette étape modifie le backend : présente-moi les changements et attends mon accord avant de toucher à un fichier hors de moteur/. Lis d'abord la section « Consignes » de docs/etapes_moteur.md, puis docs/architecture_moteur.md (§11).

- Sauvegarde = la graine et la liste des requêtes reçues (route + JSON). Reprendre = recréer la Partie avec la graine et rejouer les requêtes. Routes /api/jeu/sauvegarde et /api/jeu/reprendre.
- Les essais (boutons grisés) ne sont pas sauvegardés.

Fini quand : une partie sauvegardée en plein combat puis reprise redonne le même état. Donne-moi le scénario à jouer.
```

---

## Après la bascule

### 6.1 Lecture des effets et des cibles

```text
Étape 6.1 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md (§6 cartes/).

Lire le texte des sorts (sans règle encore) :
- cartes/Effet, cartes/ExigenceDeCible, cartes/LectureEffets (« draw two cards » → effet_piocher, 2), cartes/LectureCibles (« target creature you control » → ExigenceDeCible). Carte reçoit son champ effets, pour les éphémères et les rituels.
- Compare avec archive/moteur_v1/src/Capacite.cpp et Ciblage.cpp pour ne rien perdre de ce que l'ancien moteur savait lire.
- test/test_couverture.cpp : affiche le nombre et la liste des cartes de Kaladesh dont une ligne n'est pas lue. Une carte qui a sa constante dans codes/Cartes.hpp compte comme gérée. Le test n'échoue pas avant l'étape Fin.
- test_lecture.cpp.

Fini quand : les tests passent ; donne le chiffre de test_couverture.
```

### 6.2 Cibles

```text
Étape 6.2 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md (§7, §9).

Choisir des cibles :
- etat/Cible et contrat : cible_element(E, Rang, EstUnJoueur, Id). LancerSort reçoit ses cibles.
- regles/41_cibles.chrpp : cibles légales au lancement (un refus par motif), question_cibles et Partie::ciblesPossibles, nouvelle vérification à la résolution (dans 42_resolution, le sort échoue si toutes ses cibles sont devenues illégales).
- test_cibles.cpp.
- Backend : brancher /api/jeu/cibles et les cibles de /api/jeu/lancer (consigne 11).

Fini quand : les tests passent ; scénario navigateur.
```

### 6.3 Effets

```text
Étape 6.3 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md.

Appliquer les effets des sorts :
- regles/43_effets.chrpp : les effets lus à l'étape 6.1 qui ne demandent aucun choix au joueur : piocher, gagner ou perdre des PV, infliger des dégâts (par 44_degats), détruire, exiler, renvoyer en main, mettre des compteurs… Les choix viendront à l'étape 6.4.
- test_effets.cpp : un test par genre d'effet, avec une vraie carte du set quand c'est possible.

Fini quand : les éphémères et rituels simples marchent ; test_couverture baisse ; scénario navigateur.
```

### 6.4 Choix

```text
Étape 6.4 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md.

Poser une question au joueur :
- etat/ChoixEnAttente et contrat : choix_en_attente(...), option(Rang, Valeur).
- actions/Choisir.
- regles/62_choix.chrpp : poser la question (attente(J, decision_choix)), reprendre l'effet après la réponse, refuser une réponse invalide. Effets à choix : défausse, surveillance, mode, « you may ».
- 90_actions_d_etat : règle des légendes (choix_legende).
- test_choix.cpp.
- Backend : brancher /api/jeu/choisir (consigne 11).

Fini quand : les tests passent ; scénario navigateur.
```

### 6.5 Jetons

```text
Étape 6.5 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md.

Créer des jetons :
- cartes/Jetons : les cartes de jetons (Servo, Thopter…, set tkld de la base), chargées au démarrage, comme archive/moteur_v1/src/Jetons.cpp.
- contrat : jeton(O, Carte).
- 43_effets : effet_creer_jeton. 45_deplacements : un jeton qui quitte le champ de bataille disparaît.
- test_jetons.cpp.

Fini quand : les tests passent ; scénario navigateur.
```

### 7.1 Capacités activées

```text
Étape 7.1 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md (§6 cartes/).

Activer une capacité :
- cartes/CapaciteActivee ; LectureCapacites lit « {2}, {T}: … » (mana, engagement, sacrifice ; l'énergie viendra à l'étape 8.1).
- actions/ActiverCapacite (objet, numéro de capacité, X, cibles).
- regles/60_capacites_activees.chrpp : coût (par 32_couts), moment permis, mise sur la pile ; la résolution passe par 42 et 43.
- test_capacites_activees.cpp.
- Backend : brancher /api/jeu/activer-capacite (consigne 11).

Fini quand : les tests passent ; scénario navigateur.
```

### 7.2 Capacités déclenchées

```text
Étape 7.2 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md.

Déclencher des capacités :
- cartes/CapaciteDeclenchee ; LectureCapacites lit « When… », « Whenever… », « At the beginning of… ».
- etat/DeclencheurEnAttente et contrat : declencheur_en_attente(...).
- regles/61_declencheurs.chrpp : événement (evt_…) → déclencheur en attente → pile, quand un joueur va recevoir la priorité, dans l'ordre APNAP (choix_ordre si un joueur en a plusieurs). « you may » passe par 62_choix.
- test_declencheurs.cpp : arrive en jeu, meurt, attaque, début de l'entretien.

Fini quand : les déclencheurs « quand … arrive en jeu » marchent ; scénario navigateur.
```

### 7.3 Capacités statiques et effets continus

```text
Étape 7.3 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md (§9 faits déduits).

Effets qui durent :
- cartes/CapaciteStatique ; LectureCapacites lit « Other creatures you control get +1/+1 »…
- etat/EffetContinu et contrat : bonus, effet_mot_cle, effet_type.
- regles/11_effets_continus.chrpp : bonus, mots-clés et types donnés, capacités statiques tant que leur source est en jeu, fin des effets « jusqu'à la fin du tour » au nettoyage ; recalculer(O) quand un effet commence ou finit.
- test_effets_continus.cpp : un seigneur, un +2/+2 jusqu'à la fin du tour, une créature qui perd le vol en cours d'enchaînement.

Fini quand : les seigneurs marchent ; scénario navigateur.
```

### 7.4 Remplacements

```text
Étape 7.4 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md.

Effets « au lieu de » :
- Cherche dans le texte oracle des cartes de Kaladesh celles qui ont un effet de remplacement (« instead », « enters the battlefield tapped », « enters with … counters »…) et fais-m'en la liste.
- regles/63_remplacements.chrpp : les remplacements dont ces cartes ont besoin.
- test_remplacements.cpp.

Fini quand : les tests passent ; scénario navigateur.
```

### 8.1 Énergie et fabrication

```text
Étape 8.1 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md.

Deux mécaniques de Kaladesh :
- contrat : energie(J, N).
- regles/70_energie.chrpp : gagner de l'énergie ; la payer dans un coût (32_couts) ; refus quand elle manque, avec le manque en valeur.
- regles/71_fabrication.chrpp : Fabricate N → choix_fabrication entre N compteurs +1/+1 et N Servos 1/1.
- test_energie.cpp, test_fabrication.cpp.

Fini quand : les tests passent ; scénario navigateur.
```

### 8.2 Véhicules

```text
Étape 8.2 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md.

Piloter un véhicule :
- actions/Piloter (véhicule, créatures de l'équipage).
- regles/72_vehicules.chrpp : Crew N (engager des créatures dégagées de force totale au moins N), le véhicule devient une créature jusqu'à la fin du tour (effet_type). Un refus par motif.
- test_vehicules.cpp.
- Backend : brancher /api/jeu/piloter (consigne 11).

Fini quand : les tests passent ; scénario navigateur.
```

### 8.3 Équipements et auras

```text
Étape 8.3 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md.

Attacher un permanent :
- contrat : attache_a(O, Cible).
- regles/73_equipements.chrpp : Equip {N} (capacité activée, au moment d'un rituel, sur une créature à soi), bonus donné à la créature équipée, équipement détaché quand elle quitte le jeu.
- regles/74_auras.chrpp : lancer une aura avec sa cible, l'attacher à la résolution ; 90_actions_d_etat : aura sans objet légal → cimetière.
- test_equipements.cpp, test_auras.cpp.

Fini quand : les tests passent ; scénario navigateur.
```

### 8.4 Planeswalkers

```text
Étape 8.4 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md.

Jouer un planeswalker :
- cartes/CapaciteLoyaute ; contrat : loyaute(O, N), loyaute_activee_au_tour(O, T), attaque_planeswalker(A, P).
- regles/75_planeswalkers.chrpp : arrive avec sa loyauté, une capacité de loyauté par tour au moment d'un rituel, coût en loyauté. 50_attaque : attaquer un planeswalker. 44_degats : dégâts à un planeswalker. 90_actions_d_etat : loyauté 0 → cimetière.
- test_planeswalkers.cpp.

Fini quand : les tests passent ; scénario navigateur.
```

### 9 Mise en place et mulligan

```text
Étape 9 du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md.

Commencer une vraie partie :
- contrat : mulligans(J, N).
- actions/GarderMain, actions/Mulligan.
- 22_mise_en_place : premier joueur tiré au hasard ; mulligan de Londres (repiocher 7 cartes ; en gardant, mettre autant de cartes sous la bibliothèque que de mulligans faits) ; decision_mulligan.
- test_mise_en_place.cpp.
- Backend : brancher /api/jeu/mulligan et /api/jeu/garder-main (consigne 11).

Fini quand : on peut faire des mulligans jusqu'à garder une main ; scénario navigateur.
```

### 10.1 à 10.8 Cartes, fichier par fichier

Un même prompt pour chaque fichier, dans cet ordre. Les fichiers sont dans `moteur/editions/kaladesh/regles/` :

| Étape | Fichier | Cartes |
|---|---|---|
| 10.1 | `80_cartes_blanches.chrpp` | blanches |
| 10.2 | `81_cartes_bleues.chrpp` | bleues |
| 10.3 | `82_cartes_noires.chrpp` | noires |
| 10.4 | `83_cartes_rouges.chrpp` | rouges |
| 10.5 | `84_cartes_vertes.chrpp` | vertes |
| 10.6 | `85_cartes_multicolores.chrpp` | multicolores |
| 10.7 | `86_cartes_artefacts.chrpp` | artefacts incolores |
| 10.8 | `87_cartes_terrains.chrpp` | terrains |

```text
Étape 10.<N> du nouveau moteur : les cartes <blanches>, fichier editions/kaladesh/regles/<80_cartes_blanches.chrpp>. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la, puis docs/architecture_moteur.md (§3 editions/, §6 cartes/, §9).

1. Lance les tests : test_couverture écrit editions/kaladesh/cartes_non_gerees.md. Prends les cartes de ce groupe qui y figurent. Donne-moi la liste avant de commencer.
2. Pour chaque carte, dans cet ordre de préférence :
   - si la phrase qui manque se retrouve sur d'autres cartes, apprends-la à la lecture (LectureEffets, LectureCibles ou LectureCapacites), avec la règle de son effet si elle n'existe pas encore ;
   - sinon, écris ses règles propres dans editions/kaladesh/regles/<80_cartes_blanches.chrpp>, dans une section à son nom, avec sa constante dans editions/kaladesh/Cartes.hpp (numéro de collection) et son numéro dans cartes_a_regles_propres.
   Retire sa section de commentaires « reste / piste » du fichier de cartes.
3. Un test par carte traitée, avec la vraie carte, dans editions/kaladesh/test/<test_cartes_blanches.cpp>.
Si tout ne tient pas dans la session, arrête-toi après une carte terminée et donne la liste de celles qui restent.

Fini quand : test_couverture n'affiche plus aucune carte de ce groupe ; scénario navigateur avec deux ou trois de ces cartes.
```

### Fin : suppression de l'ancien moteur

```text
Dernière étape du nouveau moteur. Lis d'abord la section « Consignes » de docs/etapes_moteur.md et respecte-la.

- Vérifie que test_couverture donne 264 cartes sur 264, puis fais-le échouer s'il reste une carte non gérée.
- Vérifie que plus rien (backend, docker-compose, docs) ne dépend de archive/.
- Présente-moi la liste de ce que tu vas supprimer et des docs à mettre à jour, puis attends mon accord. Ensuite : git rm de archive/, et mise à jour des docs qui en parlent.
```
