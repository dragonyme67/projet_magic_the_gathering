# Choix d'implémentation du moteur

Les choix faits en codant, quand les règles officielles ou `architecture_moteur.md` laissaient plusieurs possibilités. Un choix par ligne : ce qui a été retenu, pourquoi, et où le trouver. À compléter à chaque étape.

## Règles du jeu

| Étape | Choix | Pourquoi | Où |
|---|---|---|---|
| 2.2 | Les terrains de base ont leur capacité de mana d'office, d'après leur sous-type (Forêt → {G}). | Le texte Scryfall d'un terrain de base est vide ou entre parenthèses. | `cartes/LectureCapacites.cpp` |
| 2.2 | Capacités de mana lues : « Add {G} », « {R} or {G} », « {W}, {U}, or {B} », « one mana of any color ». Les capacités qui donnent plusieurs mana (« {R}{R} ») ne sont pas lues. | Seuls ces cas existent dans les decks ; le reste viendra avec les capacités activées (7.1). | `cartes/LectureCapacites.cpp` |
| 2.2 | La réserve se vide à chaque début d'étape. | Règle 500.4 : elle se vide à la fin de chaque étape et phase, pas à la fin du tour. | `regles/20_tour.chrpp` (`vider_reserve`) |
| 2.2 | Activer une capacité de mana remet les passes de priorité à 0. | Simple et sans effet visible : le mana ne passe pas par la pile. | `regles/31_mana.chrpp` |
| 3.1 | Paiement automatique : chaque symbole de couleur avec sa couleur ; le générique avec l'incolore d'abord, puis une unité à la fois dans la couleur la plus abondante, égalité dans l'ordre blanc, bleu, noir, rouge, vert. | Garde le plus de choix pour les sorts suivants ; résultat déterministe, indépendant de l'ordre interne du store. | `regles/32_couts.chrpp` |
| 3.1 | Le joueur peut aussi choisir son paiement (mana dépensé par couleur). Il doit couvrir chaque symbole et payer exactement le coût, sinon refus `paiement_invalide`. | Comme l'ancien moteur ; laisse le joueur garder la couleur qu'il veut. | `actions/LancerSort`, `regles/32_couts.chrpp` |
| 3.1 | Un élément de pile reçoit pour identifiant sa position à l'arrivée. | Unique tant qu'il est sur la pile, sans compteur à garder dans l'état. | `regles/40_sorts.chrpp` |
| 3.1–3.2 | Choisir « le plus grand » (sommet de pile, hauteur, couleur la plus abondante) se fait en deux temps : une contrainte réunit les candidats, une autre prend le meilleur. | En CHR++, prendre tout de suite garde le premier candidat trouvé, qui dépend de l'ordre du store. | `regles/32`, `40`, `42` |
| 3.2 | Un objet qui quitte le champ de bataille redevient neuf : dégagé, sans compteur ni dégâts, `arrive_au_tour` effacé. Il revient chez son propriétaire hors du champ de bataille et de la pile. | Règle 400.7 : un objet qui change de zone est un nouvel objet. | `regles/45_deplacements.chrpp` |
| 4.1 | Sans attaquant déclaré, les étapes des bloqueurs et des dégâts sont sautées. | Règle 508.8. | `regles/20_tour.chrpp` |
| 4.1 | L'étape des attaquants attend toujours une déclaration, même vide. | Le moteur ne décide pas à la place du joueur. | `regles/20_tour.chrpp` |
| 4.2 | Un bloqueur qui quitte le jeu garde son lien `bloque(B, A)` : l'attaquant reste bloqué. | Règle 509.1h. | `regles/45_deplacements.chrpp` |
| 4.4 | Plusieurs bloqueurs : l'attaquant répartit librement ses dégâts, sans ordre des bloqueurs. Avec le piétinement, chaque bloqueur reçoit d'abord des dégâts mortels. | Règles actuelles (Foundations, 2024), qui ont supprimé l'ordre des bloqueurs. | `regles/52_degats_de_combat.chrpp` |
| 4.4 | Un seul bloqueur : la répartition est automatique (tout au bloqueur, ou dégâts mortels puis le surplus au joueur avec le piétinement). | Il n'y a aucun choix utile à demander. | `regles/52_degats_de_combat.chrpp` |
| 4.4 | L'étape des dégâts d'initiative n'a lieu que si une créature du combat a l'initiative ou la double initiative. | Règle 510.4. | `regles/52_degats_de_combat.chrpp` |
| 5 | Les actions d'état sont vérifiées chaque fois qu'un joueur reçoit la priorité. | Règle 117.5. | `regles/90_actions_d_etat.chrpp` |
| 5 | Une fois la partie finie, toute demande est refusée (`partie_terminee`) par `demandeur(J)`, ajouté avant chaque action. | Un seul endroit pour ce refus, au lieu d'un par action. | `regles/95_refus_par_defaut.chrpp`, `partie/Partie.cpp` |
| 6.1 | Un effet = genre, quantité, sujet (contrôleur, source, cible n, adversaires, chaque créature, tes créatures, créatures adverses), plus bonus ou valeur. Codes des sujets dans `codes/Sujets.hpp` (fichier ajouté). | Un même format pour sorts, capacités activées et déclenchées. | `cartes/Effet.hpp` |
| 6.1 | « it », « that creature » désignent la dernière cible lue, sinon la source. Le nom de la carte devient « this ». | Couvre « Put a +1/+1 counter on it » comme « … to target creature and it gains … ». | `cartes/LectureEffets.cpp` |
| 6.1 | Une ligne est lue en entier ou pas du tout : pas d'effet partiel. Une ligne non lue va dans `Carte::lignesNonLues` (champ ajouté), qui sert à la couverture. | Un sort à moitié appliqué serait faux sans qu'on le voie. | `cartes/LectureCapacites.cpp` |
| 6.2 | Une seule suite de contrôles des cibles (`controler_cible`) : au lancement chaque échec est un refus par motif, à la résolution il rend la cible illégale. Le sort est sans effet si toutes ses cibles sont illégales. | Mêmes conditions aux deux moments (601.2c, 608.2b), écrites une fois. | `regles/41_cibles.chrpp`, `42_resolution.chrpp` |
| 6.2 | `Partie::ciblesPossibles` essaie chaque joueur et chaque permanent avec l'action interne `TesterCible` (ajoutée). | Ce sont les règles qui disent si une cible convient, comme pour les boutons grisés. | `partie/Partie.cpp`, `actions/TesterCible` |
| 6.2 | Les cibles sont gardées par l'élément de pile (`ElementPile::cibles`, fait `cible_element`) et oubliées quand il quitte la pile. | Les identifiants d'élément sont réutilisés : une cible oubliée irait au sort suivant. | `regles/42_resolution.chrpp` |
| 6.3 | Effets appliqués un par un dans l'ordre du texte ; pour chacun, les objets visés sont d'abord tous notés (`vise_objet`), puis l'effet s'applique à chacun. | « Destroy all creatures » déplace des objets : on ne parcourt pas le champ de bataille en le modifiant. | `regles/43_effets.chrpp` |
| 6.3 | Défausse, regard et jetons sont lus mais sans effet jusqu'aux étapes 6.4 et 6.5 ; un sort dont une ligne n'est pas lue se lance quand même, sans cet effet. | Comme l'ancien moteur ; `test_couverture` dit ce qui manque. | `regles/43_effets.chrpp` |
| 6.3 | Indestructible protège de « destroy » et des dégâts mortels (y compris contact mortel), pas d'une endurance de 0. | 702.12b. | `regles/43_effets.chrpp`, `90_actions_d_etat.chrpp` |

## Interface et backend

| Étape | Choix | Pourquoi | Où |
|---|---|---|---|
| B.1 | Les clés de refus et d'événements reprennent celles de l'ancien moteur quand elles existent (`pas_la_priorite`, `piocher`, `debut_etape`…). | Le front les lit déjà. | `textes/` |
| B.2 | `avancer` et `resoudre` font passer la priorité au joueur attendu jusqu'à l'étape voulue. Ils s'arrêtent avant quand une autre décision est attendue, quand la pile n'est pas vide ou quand la partie est finie. | Le front s'en sert pour passer les étapes tout seul ; le moteur n'a que `PasserPriorite`. | `backend/services/Coups.cc` |
| B.2 | Mana demandé sans couleur : la première couleur que les règles acceptent. | Le front envoie `mana: null` pour un terrain d'une seule couleur. | `backend/services/Coups.cc` |
| B.2 | Lancer un sort sans paiement choisi engage d'abord les terrains qu'il faut. Ils sont choisis un à un en simulant (`Partie::essayer`) : à chaque fois, celui qui réduit le plus le mana manquant ; égalité : le moins de couleurs. Rien n'est engagé si même avec les terrains le sort n'est pas payable. | La réserve se vide à chaque étape : engager à la main avant chaque sort est pénible. Les règles décident ; rien n'est recopié en C++. | `backend/services/Paiement.cc` |
| 6.3 | Force et endurance du JSON comptent les bonus en cours ; un mot-clé donné est ajouté à la description. `energie` du joueur est la vraie valeur. | Sans changer le format attendu par le front. | `backend/services/PartieJson.cc` |
| B.2 | `manaManquant` compte la réserve et les terrains libres ; il vaut 0 si le sort est refusé pour une autre raison (moment, priorité). Un sort à cibles est essayé avec la première cible légale de chaque rang. | Grise ce qui est trop cher ; le clic donne la vraie raison sinon. | `backend/services/PartieJson.cc` |
| B.2 | Routes sans action dans le nouveau moteur (bac à sable, mulligan, garder-main, piloter, activer-capacite, choisir, degager) : refus 409 `pas_encore_gere`, rien n'est joué. `/cibles` renvoie `[]`. | Le front continue de marcher ; chaque route revient avec son étape. | `backend/services/Coups.cc` |
| B.3 | Sauvegarde = graine + requêtes reçues (route et corps), y compris celles refusées par le moteur ; pas celles refusées avant lui (`pas_encore_gere`, corps invalide). | Rejouer redonne le même état et le même journal, refus compris. | `backend/services/JeuService.cc` |
| B.2 | Le front prévient avant de passer la priorité ou d'aller à la phase suivante s'il reste du mana en réserve. | Le mana serait perdu (règle 500.4). | `frontend/src/pages/Jeu.tsx` |
