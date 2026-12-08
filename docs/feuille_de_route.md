# Feuille de route du moteur — moteur jouable, arbitre CHR++ plus tard

État de départ : étapes 1, 2, 3a–3d faites (tests, Journal, Executeur, phases simplifiées, terrain, `FinDePhase`, réserve de mana ; 3c `8676d4a` et 3d `65d9686` committées en local, branche `nouvelle_structure_moteur`).
Sources : sujet de V. Barichard, cahier des charges (`docs/`), code de `moteur/`, `data/database.sqlite` (264 cartes Kaladesh distinctes).

## 1. Objectif et définition de « fini »

Décisions d'Alex (6 déc. 2026) : on vise un **moteur fonctionnel**. Le CHR++ n'est **pas dans ce lot** ; il se fera plus tard. Une personne joue les deux côtés (hot-seat).

À la fin des étapes 4 à 16, `magic_core` sait **tout faire** pour jouer une partie complète à deux joueurs avec le set Kaladesh, derrière une interface d'arbitre stable. Les règles sont alors tenues par un **arbitre de base écrit en C++** (`ArbitreBasique`, provisoire). Plus tard, l'écriture de l'arbitre CHR++ (étape 17) remplace cette classe sans toucher au reste du C++.

Critères de fin globaux :
- une partie complète (mise en place, tours, pile, combat, victoire) se joue en console et dans le navigateur, une personne contrôlant les deux joueurs ;
- chaque événement du journal porte sa cause, une règle nommée, ses paramètres, et se transforme en phrase par gabarit ;
- un arbitre se branche derrière l'interface `Arbitre` sans modifier l'Executeur : c'est ce qui permettra d'y mettre le CHR.

## 2. Qui fait quoi : C++ contre CHR

Principe : **le C++ sait FAIRE, l'arbitre sait si on PEUT et ce qui S'ENSUIT.** Dans ce lot, l'arbitre est `ArbitreBasique` (C++) ; la colonne « Arbitre CHR » décrit ce qu'il fera plus tard, et ce que `ArbitreBasique` tient en attendant.

| Domaine | C++ (étapes 4–16) | Arbitre CHR (étape 17) |
|---|---|---|
| État | zones, objets, contrôleur, compteurs, dégâts, jetons, pile, priorité, combat, énergie, loyauté, statut des joueurs | — |
| Actions du joueur | types d'action, données (cibles, coût, modes, X), exécution des parties mécaniques (déplacer, payer, empiler) | **légalité** : refus nommé + paramètres |
| Tour | table des étapes, actions de tour sans choix (dégagement, pioche, nettoyage), passage de priorité | quand une action est permise dans une étape |
| Coûts | analyse `{2}{R}`, `peut_payer`, paiement du mana, énergie | « ce sort peut-il être lancé maintenant ? » (timing, éphémère, éclair) |
| Pile | structure, empiler/dépiler, résolution de base (permanent entre en jeu) | effet de chaque sort et capacité, échec si cible illégale |
| Combat | structure `Combat`, déclaration, assignation, primitive `infliger_degats` | qui peut attaquer ou bloquer (vol, portée, menace…), double initiative, lien de vie, contact mortel, piétinement |
| Actions basées sur l'état | **la boucle** (avant chaque priorité, jusqu'au point fixe) et les faits exposés | **la liste des ABE** : mort à 0 PV, dégâts létaux, légendes, auras, jetons, pioche vide |
| Capacités | modèle, bus d'événements, mise sur la pile des déclencheurs (ordre APNAP) | quelles capacités existent, ce qu'elles font |
| Kaladesh | état et primitives (énergie, équipage, fabrication, loyauté) | règles de ces mécaniques et scripts des cartes |
| Explication | structure, chaîne de causes, gabarits, `Explicateur`, JSON, UI | **noms de règles et paramètres** (le contenu) |

Ce qui ne va jamais dans l'arbitre : algorithmes (appariement du mana, énumération des cibles possibles), mise en forme, JSON, HTTP.
Ce qui ne va jamais dans l'Executeur : un « on a le droit » ou un « alors il se passe aussi ». Si l'Executeur contient un `if` de règle, il est à migrer en CHR.

## 3. Le contrat C++ ↔ CHR (à figer à l'étape 4)

Aujourd'hui : `demande(joueur, type, objet, mana)` → un `Verdict` (une règle de refus). Lecture seule. Il faut trois autres crochets, sinon le CHR ne pourra ni résoudre ni réagir.

```
Arbitre {
  valider(etat, joueur, action)  -> Verdict{regle, params}         // lecture seule
  reagir(etat, evenement, operation)    -> void   // déclencheurs, remplacements ; écrit via operation
  verifierEtat(etat, operation)         -> bool   // une passe d'ABE ; true si quelque chose a changé
  resoudre(etat, element, operation)    -> void   // effet d'un sort ou d'une capacité
}
Operation operation : primitives d'écriture (deplacer, infliger_degats, changer_vie, piocher, creer_jeton,
            poser_compteur, ajouter_mana, gagner_energie, attacher, detruire, ...).
            Chaque appel : operation.xxx("nom_de_regle", params...) → un Evenement avec cause = événement en cours.
```

- `ArbitrePermissif` et un `ArbitreBasique` en C++ implémentent ces crochets, donc **chaque étape se teste et se joue sans CHR**.
- `ArbitreBasique` contient les règles générales minimales dont une partie a besoin (légalité, ABE, résolution des permanents). Toute règle y est écrite comme une règle nommée, dans un seul fichier, pour être traduite ensuite en `.chrpp` sans surprise. Il ne faut jamais en mettre dans l'Executeur.
- Hors lot, mais conseillé : une **règle témoin** `.chrpp` par crochet, pour vérifier que le contrat tient côté CHR avant d'avoir bâti dessus. À décider à l'étape 4 (une demi-journée) ; sans elle, le risque est un contrat conçu à l'aveugle.
- Les arguments de contrainte CHR restent des entiers (identifiants) ; les règles lisent le reste par des fonctions de `Tools` (`etat.actionCourante`, `sur_le_champ(...)`). À valider par prototype : comment `chrppc` gère les paramètres mutables (`Operation&`) et la durée de vie du magasin.
- Magasin CHR **recréé à chaque passe** (Etat reste la source de vérité). Cela règle le point ouvert « contrainte `demande` jamais consommée » ; sinon, ajouter une dernière règle `accepte @ demande(_,_,_) <=> true`.

Boucle d'une action (dans `Partie::appliquer`) :
1. `valider` → refus ? sortie avec règle, paramètres, explication. Aucun changement d'état.
2. Exécution mécanique (payer, empiler, déplacer).
3. Répéter jusqu'à stabilité : événements → `reagir` ; `verifierEtat` ; déclencheurs en attente → pile.
4. Donner la priorité. Sortie : état, événements, choix en attente.

## 4. L'explication dépend-elle de l'arbitre ?

En partie seulement. Trois couches :

1. **Mécanique (C++, avant l'arbitre)** : `Evenement{id, cause, source, regle, parametres}`, chaîne de causes (`chaine(id)` remonte jusqu'à l'action du joueur), `Explicateur` (gabarit FR par identifiant de règle), JSON, panneau du front. Elle se fait **tout de suite** (étape 5) et sert à tous les événements écrits ensuite.
2. **Événements produits par le C++** (piocher, produire du mana, fin de tour, jouer un terrain…) : leurs gabarits s'écrivent maintenant, sans CHR. Aujourd'hui leur texte est écrit en dur dans `Executeur.cpp` ; il passe en gabarits.
3. **Raisons produites par le CHR** (refus, déclencheurs, ABE, effets de cartes) : l'identifiant et les paramètres viennent de la règle. **Chaque règle nommée reçoit son gabarit en même temps qu'elle** (étape 17). Un test lit les noms de règles (`ArbitreBasique` aujourd'hui, `Regles.chrpp` plus tard) et échoue si l'un n'a pas de gabarit.

Donc : l'infrastructure et le format ne demandent pas le CHR ; le **contenu** des explications est écrit avec les règles. `translate()` dans `ArbitreChr.cpp` fait déjà cela pour les refus ; l'étape 5 le généralise.

## 5. Plan par étapes

Taille : S (quelques heures), M (1–2 jours), L (3 jours ou plus), estimation à titre indicatif.
Règle de livraison : chaque étape finit avec ses tests dans `test/`, sa commande console et sa route backend (JSON décrit dans `openapi.yaml`). Le front est rattrapé aux étapes 4 (minimum) et 15.

### Phase A : fondations

**Étape 4 — Contrat C++↔CHR et assainissement** · M
- Objectif : figer les crochets du §3 ; créer `ArbitreBasique` ; retirer les raccourcis de test de l'API joueur ; rattraper les points ouverts.
- Pourquoi maintenant : tout ce qui suit s'appuie sur ces crochets ; chaque règle écrite avant eux serait à refaire.
- Fichiers : `Arbitre.hpp`, nouveau `ArbitreBasique.hpp/.cpp`, `ArbitreChr.cpp/.hpp` (inchangé, non branché par défaut), `Regles.chrpp` (gelé), `Tools.*`, `Partie.cpp`, `Action.hpp`, `console/Console.cpp`, `backend/controllers/JeuController.*`, `frontend` (`BibliothequeComponent`), `test/` (découper par domaine).
- Contenu :
  - interface `Arbitre` étendue + `ArbitreBasique` (reprend les règles actuelles de `Regles.chrpp` : tour, terrain, mana) ;
  - `Piocher`, `Deplacer`, `Engager`, `Degager`, `ChangerVie`, `FinDuTour` deviennent des actions **debug** (arbitre permissif, drapeau `modeBac`) ; l'API joueur ne garde que `JouerTerrain`, `FinDePhase`, puis `PasserPriorite`… (corrige « FinDuTour accepté dans toute phase », `Deplacer`/`ChangerVie` sans règle) ;
  - console : commandes `JouerTerrain` et `FinDePhase`, et `jouer` n'utilise plus `Action::deplacer` ;
  - backend : routes `JouerTerrain`, `FinDePhase` ; `partieJson` envoie `phase`, `joueurAttendu`, `terrainsJoues` ;
  - front : retirer le clic `piocher()` (409), bouton « Fin de phase ».
- Fin : `ctest` vert ; `Partie` utilise `ArbitreBasique` par défaut, `ArbitreChr` reste compilé mais débranché ; en console, la partie de 3d se joue de bout en bout sans `deplacer`.

**Étape 5 — Infrastructure d'explication** · M
- Objectif : événements structurés, chaîne de causes, texte généré par gabarit.
- Pourquoi maintenant : tout événement écrit ensuite naît déjà au bon format ; évite de réécrire le texte de chaque étape.
- Fichiers : `Evenement.hpp` (`source` moteur/chr, `regle`, `parametres`, `cr` optionnel), `Journal.hpp`, `Executeur.cpp` (retirer les textes en dur), nouveaux `Explicateur.hpp/.cpp` et `regles/gabarits.json`, `Partie.hpp` (`Resultat` : refus structuré), `JeuController` (`evenementJson` envoie `parametres`, `cause`, `texte`).
- Contenu : `Explicateur::phrase(evenement)`, `Explicateur::chaine(id)` ; refus journalisés (règle, paramètres) ; gabarits `{joueur}`, `{objet}` résolus depuis l'état ; test de couverture (chaque `regle` émise par l'Executeur ou nommée dans `Regles.chrpp` a un gabarit).
- Fin : le champ `texte` n'est plus écrit à la main ; un scénario (jouer terrain, engager, fin de tour) donne la chaîne attendue en 2–3 phrases ; test de couverture des gabarits rouge si on retire un gabarit.

### Phase B : tour, pile, sorts

**Étape 6 — Structure complète du tour** · M
- Objectif : toutes les étapes du tour, avec leurs actions de tour.
- Pourquoi : la pile, le combat et les déclencheurs « au début de… » en dépendent.
- Fichiers : `Etat.hpp/.cpp` (`Phase` + `Etape`), `Executeur.cpp`, `Etat::finDuTour`, `ArbitreBasique` (action permise dans l'étape), tests.
- Contenu : dégagement (sans priorité) · entretien · pioche (le premier joueur saute la pioche au tour 1) · principale 1 · combat : début, attaquants, bloqueurs, dégâts (+ initiative), fin · principale 2 · fin · nettoyage (défausse à 7, effets « jusqu'à la fin du tour » et dégâts retirés ; la défausse devient un **choix en attente**, voir étape 9). Les actions de tour restent en C++.
- Fin : enchaînement testé étape par étape ; pioche au tour 1 ; `FinDePhase` fait avancer d'une étape ; réserve vidée à chaque étape ; événements `debut_etape(…)` envoyés à `reagir`.

**Étape 7 — Pile et priorité** · L
- Objectif : pile, passage de priorité à deux joueurs, résolution.
- Pourquoi : c'est le plus gros chantier ; sorts, capacités, combat et déclencheurs passent par là.
- Fichiers : `Etat.hpp` (`pile`, `joueurAvecPriorite`, `passesConsecutives`), `Action.hpp` (`PasserPriorite`, remplace `FinDePhase`), `Executeur.cpp`, `Partie.cpp`, `Pile.hpp`, `ArbitreBasique` (refus « pas la priorité »).
- Contenu : le joueur actif reçoit la priorité ; deux passes consécutives avec pile vide → étape suivante ; sinon résolution du sommet (`resoudre`) puis priorité au joueur actif ; `ElementPile` (sort, capacité activée, capacité déclenchée) ; un seul client joue les deux côtés : `joueurAvecPriorite` indique pour qui on agit.
- Fin : scénarios : réponse de l'adversaire, résolution dans l'ordre inverse, étape sautée si les deux passent ; `refus` hors priorité.

**Étape 8 — Coûts et lancer un sort** · L
- Objectif : lancer un sort en payant son coût ; capacités de mana sans pile.
- Pourquoi : première vraie partie jouable (créatures et rituels) ; c'est ce qui dépense le mana de 3d.
- Fichiers : `Carte.hpp/.cpp` (`Cout` analysé : générique, couleurs, `{X}`, hybride, énergie), nouveaux `Cout.hpp/.cpp`, `Action.hpp` (`LancerSort`, `ActiverCapaciteMana` remplace `Engager`), `Executeur.cpp`, `Tools.*` (`peut_payer`, `est_ephemere`, `a_eclair`), `ArbitreBasique` (timing, mana insuffisant).
- Contenu : annonce (CR 601.2) : carte → pile, choix de X, coût total, paiement (appariement automatique + paiement choisi optionnel), puis entrée en jeu d'un permanent à la résolution ; mal d'invocation (`entreEnJeuAuTour` sur `Objet`) ; hook `modifier_cout` (Affinity, 1 carte).
- Fin : lancer une créature avec 2 Montagnes + 1 autre ; refus « mana insuffisant » avec le manque en paramètre ; X ; éphémère lancé en réponse ; rituel refusé hors phase principale.

**Étape 9 — Ciblage et choix** · M
- Objectif : cibles, modes, choix en attente.
- Pourquoi : presque tous les sorts de Kaladesh ciblent (99 cartes contiennent « target ») ; la défausse du nettoyage en est le premier cas.
- Fichiers : `Action.hpp` (`Cible`, liste de cibles dans `LancerSort`, `Choisir`), `Etat.hpp` (`ChoixEnAttente`), `Executeur.cpp`, `Tools.*` (`cibles_possibles`), `ArbitreBasique` (cible illégale).
- Contenu : cibles choisies à l'annonce ; revalidation à la résolution (échec total si toutes illégales) ; choix « peut », mode, ordre de déclencheurs simultanés, défausse, regard sur la bibliothèque (surveillance) ; `joueurAttendu` reflète le joueur qui doit choisir.
- Fin : sort ciblé, cible disparue avant résolution = rien ne se passe, événement `echec_cible` ; défausse à 8 cartes en main ; le choix refuse un identifiant non proposé.

### Phase C : combat et fin de partie

**Étape 10 — Combat complet** · L
- Objectif : attaque, blocage, dégâts, avec ou sans initiative.
- Fichiers : `Etat.hpp` (`Combat{attaquants, cibleAttaque, bloqueurs, degats}`), `Action.hpp` (`DeclarerAttaquants`, `DeclarerBloqueurs`, `RepartirDegats`), `Executeur.cpp`, `Tools.*` (vol, portée, menace, défenseur, mal d'invocation), `ArbitreBasique`, `Carte.hpp` (mots-clés lus depuis `mots_cles` de la base).
- Contenu : engager les attaquants (sauf vigilance), attaque contre un joueur ou un planeswalker, blocs, répartition des dégâts (figer la version des règles : l'ordre d'assignation des dégâts a été supprimé en 2024), double initiative (deux étapes de dégâts), piétinement, contact mortel, lien de vie, retrait du combat.
- Pourquoi après les sorts : on peut mettre des créatures en jeu **en les lançant**, pas par `deplacer`.
- Fin : combat à un attaquant bloqué/non bloqué ; vol/portée ; initiative ; dégâts marqués sur les créatures (pas encore de mort : étape 11) ; vie du joueur modifiée avec cause « dégâts de combat ».

**Étape 11 — Actions basées sur l'état et fin de partie** · M
- Objectif : la boucle d'ABE côté C++ et les faits exposés au CHR.
- Pourquoi : sans elle, aucune créature ne meurt ni aucune partie ne se termine.
- Fichiers : `Etat.hpp` (`Joueur.statut` : en jeu / perdu / gagnant ; `partieTerminee`), `Partie.cpp` (boucle CR 704.3, jusqu'au point fixe), `Tools.*` (`endurance_courante`, `degats_letaux`, `loyaute`, `a_pioche_a_vide`, …), `Action.hpp` (`Abandonner`), `ArbitreBasique` (ABE : 0 PV, dégâts létaux, légendes, auras, jetons, pioche vide).
- Contenu : la boucle tourne avant chaque octroi de priorité ; elle appelle `verifierEtat` jusqu'à ce que plus rien ne change ; `Executeur` marque « a pioché dans une bibliothèque vide » au lieu de renvoyer une erreur ; fin de partie : plus aucune action, `Resultat` indique le vainqueur.
- Fin : créature à dégâts létaux au cimetière avec cause ; 0 PV → partie terminée ; pioche à vide ; `Abandonner` ; une partie complète se joue jusqu'à la victoire avec l'arbitre de test.

### Phase D : capacités et Kaladesh

**Étape 12 — Capacités, événements, effets continus** · L
- Objectif : activées, déclenchées, statiques ; effets de durée ; effets de remplacement minimaux.
- Fichiers : `Etat.hpp` (contrôleur, compteurs, jetons, attachement, `EffetContinu{portee, duree, horodatage}`), nouveau `Operation.hpp/.cpp`, `Registre.hpp` (carte → effet ; une carte sans effet écrit est **jouable** : permanent normal ; sort ou capacité sans effet = résolution à vide, journalisée `effet_non_implemente` et affichée dans l'explication, jamais en silence ; refus au lancer en option de config), `Executeur.cpp` (bus d'événements), `Tools.*` (caractéristiques courantes = base + compteurs + effets continus).
- Contenu : bus d'événements (entre en jeu, quitte une zone, meurt, dégâts, pioche, début d'étape, sort lancé…) ; déclencheurs en attente → pile en ordre APNAP au prochain octroi de priorité ; capacités activées (coût + effet, `ActiverCapacite`) ; effets « jusqu'à la fin du tour » ; **couches 613 exclues** : un horodatage simple suffit pour le set. Hook `avant(evenement)` pour les remplacements : une seule carte du set contient « instead » (Torrential Gearhulk), donc le garder minimal.
- Fin : un script de test C++ pose un déclencheur « quand ceci entre en jeu » ; il se met sur la pile, se résout, journal avec chaîne `entrer_en_jeu → declencheur → effet` ; effet « +2/+2 jusqu'à la fin du tour » disparu au nettoyage.

**Étape 13 — Mécaniques et types propres à Kaladesh** · L
- Objectif : support C++ de ce que le set exige. D'après `database.sqlite` : énergie 47 cartes, fabrication 14, pilotage (`Crew`) 15 dont 11 véhicules, 6 planeswalkers, 5 auras, 2 équipements, jetons 28, X (2), éclair 2, surveillance 10, vol 22.
- Fichiers : `Etat.hpp` (`energie`, compteurs, `loyaute`, véhicule→créature jusqu'à la fin du tour, attaché), `Action.hpp` (`ActiverCapacite` avec loyauté, `Equiper`, `Piloter`), `Executeur.cpp`, `Tools.*`, `Carte.*` (type, loyauté, mots-clés).
- Contenu : énergie (gagner, payer, refus si insuffisante) ; véhicules (devient créature d'artefact jusqu'à la fin du tour, équipage en engageant des créatures de force totale ≥ N) ; fabrication (compteurs +1/+1 ou jeton Servo, choix à l'entrée) ; planeswalkers (loyauté, une capacité par tour, vitesse d'un rituel) ; auras (cible à l'annonce, rattachement) ; équipement (`Equiper`) ; jetons (création, disparition hors du champ).
- Fin : un scénario par mécanique (par exemple : payer 2 énergie sans en avoir 1 est refusé ; piloter un véhicule puis attaquer).

### Phase E : partie complète et interface

**Étape 14 — Mise en place et gestion de partie** · M
- Objectif : de la config à la première action.
- Fichiers : `Partie.cpp`, `io/DeckRepository.cpp` (`data/decks.json`), `Action.hpp` (`Mulligan`, `GarderMain`), config.
- Contenu : choix du premier joueur (pile ou face à graine fixe), mulligan (version à figer, par exemple Londres), validation du deck à la création (60 cartes, cartes du set présentes), sérialisation d'une partie en cours (sauvegarde/reprise).
- Fin : deck invalide refusé avec explication ; mulligan jusqu'à une main acceptée ; même graine = même partie rejouable (test de rejeu).

**Étape 15 — Backend et frontend complets** · L
- Objectif : toute l'API exposée et jouable depuis le navigateur.
- Fichiers : `backend/controllers/JeuController.*` (une route par action, schéma JSON par action en entrée et en sortie), `openapi.yaml`, `frontend/` (zones, pile, priorité, cibles, choix, combat, panneau d'explications, pop-up de refus).
- Contenu : l'état complet (pile, étapes, joueur ayant la priorité, combat, énergie…) ; réponse = nouvel état + événements de l'action + explications ; l'UI suit `joueurAttendu` et `choixEnAttente` : une personne joue les deux côtés, la main du joueur concerné s'affiche en grand et celle de l'autre est masquée par un interrupteur.
- Fin : une partie complète jouable dans un seul onglet, en alternant les deux côtés ; chaque refus montre sa raison ; le JSON de chaque route est vérifié par un test d'API.

**Étape 16 — Outillage pour l'arbitre** · S–M
- Objectif : rendre l'écriture des règles (C++ puis CHR) sûre et rapide.
- Fichiers : `test/scenarios/` (faits initiaux + actions → état et événements attendus), `Registre`, script de couverture (règles de `ArbitreBasique` ↔ gabarits ↔ cartes), `README` « ajouter une règle ou une carte ».
- Fin : `ctest` lance tous les scénarios ; rapport « cartes du set : implémentées / non implémentées » ; un gabarit manquant fait échouer le test.

### Phase F : plus tard, hors de ce lot

**Étape 17 — Arbitre CHR++** (hors lot, à planifier après l'étape 16)
Remplacer `ArbitreBasique` par des règles dans `regles/*.chrpp`, avec pour chaque règle un nom, un gabarit et un scénario :
1. **Légalité** : tour, priorité, terrains, timing des sorts, coûts, cibles, attaquants, bloqueurs, équipage, loyauté, équipement.
2. **Actions basées sur l'état** : 0 PV, pioche à vide, créature d'endurance 0 ou à dégâts létaux (contact mortel), planeswalker à 0 loyauté, règle des légendes, aura ou équipement mal attachés, jetons hors champ, compteurs +1/+1 et −1/−1.
3. **Combat** : restrictions de blocage, initiative, piétinement, lien de vie, contact mortel.
4. **Mots-clés** et mécaniques Kaladesh (énergie, véhicules, fabrication).
5. **Cartes** : un script par carte, enregistré par `oracle_id`. Les 264 cartes se répartissent ainsi : 5 terrains de base et 14 cartes à mots-clés seuls sont quasi sans script ; les 245 autres ont un effet. C'est la plus grosse part de l'étape 17.

## 6. Ordre et dépendances

```
4 contrat ──► 5 explication ──► 6 tour ──► 7 pile ──► 8 coûts/sorts ──► 9 ciblage ──► 10 combat ──► 11 ABE ──► 12 capacités ──► 13 Kaladesh ──► 14 mise en place ──► 15 front ──► 16 outillage   ┆ plus tard : 17 CHR
```

- 5 avant 6 : on écrit les événements une seule fois, au bon format.
- 7 avant 8 : un sort passe par la pile.
- 10 après 8 : les attaquants arrivent par un vrai sort.
- 11 après 10 : les dégâts doivent exister pour tuer.
- 12 après 11 : « quand ceci meurt » a besoin des ABE.
- Les cartes dont l'effet n'est pas écrit restent jouables (voir étape 12) ; leurs effets sont écrits avec `ArbitreBasique` ou plus tard en CHR.

## 7. Hors périmètre du MVP

Couches 613, effets de remplacement généraux, prévention de dégâts générale, copie de sorts, plus de deux joueurs, side-board, timing de tournoi, tout set autre que Kaladesh.

## 8. Décisions prises (Alex, 6 déc. 2026)

1. **Règles officielles** : le moteur fonctionnel prime. Proposition retenue : la dernière version publiée des Comprehensive Rules au démarrage de l'étape 10, notée dans le README. Choix de simplification : mulligan de Londres ; l'attaquant répartit librement ses dégâts entre les bloqueurs (pas d'ordre d'assignation, supprimé des règles en 2024) ; pas de couches 613.
2. **Un joueur contrôle les deux côtés** (hot-seat) : pas de mode adversaire passif, pas d'authentification par joueur, pas de parties simultanées. Le moteur garde deux joueurs et `joueurAttendu`.
3. **CHR hors de ce lot** : l'arbitre de ce lot est `ArbitreBasique` (C++). L'étape 17 est reportée. Question restante : un `.chrpp` par carte ou des briques de données, à trancher à ce moment.
4. **Le CHR résoudra aussi les effets** (cahier des charges) : les crochets `resoudre` et `verifierEtat` restent dans le contrat ; `ArbitreBasique` les implémente en attendant.
5. **Magasin CHR recréé par passe** : conservé pour l'étape 17 (sans conséquence dans ce lot).

## 9. Points ouverts connus, et où ils tombent

| Point | Étape |
|---|---|
| `FinDuTour` accepté dans toute phase | 4 |
| `Deplacer`/`Engager`/`Degager`/`ChangerVie` sans règle (sauf `pas_son_tour`) | 4 (mode debug) |
| Console `jouer` utilise `Action::deplacer` | 4 |
| Routes backend `JouerTerrain`/`FinDePhase` absentes ; `phase`, `joueurAttendu`, `terrainsJoues` non envoyés | 4 |
| `parametres` absents de `evenementJson` | 5 |
| Contrainte CHR `demande` jamais consommée | 17 (le CHR est débranché dans ce lot ; voir §3) |
| `BibliothequeComponent` appelle `piocher()` (409) | 4 |
| Bibliothèque vide : erreur au lieu d'une ABE | 11 |
