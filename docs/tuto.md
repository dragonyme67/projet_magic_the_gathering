# Jouer à Magic : The Gathering avec ce programme

Un tutoriel pour quelqu'un qui n'a jamais joué. Les captures viennent du jeu (set Kaladesh, deux joueurs sur le même écran : Alice en haut, Bob en bas).

## 1. Le but

Chaque joueur commence avec **20 points de vie** (PV). On gagne quand les PV de l'adversaire tombent à **0**. On les fait baisser en attaquant avec des créatures. On perd aussi si on doit piocher dans une pioche vide, ou si on abandonne.

## 2. Ce qu'il y a sur la table

![L'écran au début d'une partie](images/01_debut.jpg)

Chaque joueur a quatre endroits :

| Endroit | Ce que c'est |
|---|---|
| **Main** | Vos cartes en secret (7 au début). Seul le joueur qui doit jouer voit sa main : l'autre est face cachée. |
| **Pioche** | Le paquet de cartes (« bibliothèque »). Le nombre dessous = les cartes restantes. On pioche une carte au début de son tour. |
| **Champ de bataille** | Les cartes en jeu (terrains, créatures…), dans la grande zone grise au centre. |
| **Cimetière** | Les cartes détruites ou utilisées. Un clic dessus montre tout le cimetière. |

Une cinquième zone, l'**exil**, accueille les cartes retirées du jeu. Les **PV** sont à gauche (Alice en haut, Bob en bas) et dans la barre de chaque joueur, avec son **mana** disponible (couleurs W blanc, U bleu, B noir, R rouge, G vert, C incolore) et son énergie.

## 3. Les cartes

- **Terrain** : sert à produire du **mana**, la monnaie du jeu. Il ne coûte rien. On en pose **un seul par tour**.
- **Créature** : elle a une **force** et une **endurance** (« 1/2 » = elle inflige 1 dégât et meurt si elle en reçoit 2 en un tour). Elle reste en jeu.
- **Rituel** et **éphémère** : un sort qu'on lance une fois, puis il va au cimetière. Un rituel se lance seulement pendant sa propre phase principale ; un éphémère à tout moment.
- **Artefact**, **enchantement** : des permanents qui restent en jeu. Une **aura** s'attache à une créature. Un **équipement** s'attache après avoir payé son coût d'équipement. Un **véhicule** devient créature quand on le **pilote**.
- **Planeswalker** : un permanent avec une **loyauté** ; chaque tour, une capacité qui l'augmente ou la diminue.

Le **coût** est écrit en haut à droite de la carte, par exemple `{1}{W}` : une plaine (W) plus n'importe quoi (1). Le `{1}` se paie avec n'importe quelle couleur.

## 4. Le tour

Les joueurs jouent chacun leur tour. Un tour se compose de **phases** :

1. **Début** : le joueur dégage ses cartes engagées (elles se redressent), puis pioche une carte. Celui qui commence ne pioche pas à son premier tour.
2. **Phase principale 1** : on pose un terrain, on lance des sorts.
3. **Combat** : on déclare les attaquants, l'adversaire déclare ses bloqueurs, les dégâts sont infligés.
4. **Phase principale 2** : comme la première, après le combat.
5. **Fin** : si on a plus de 7 cartes en main, on défausse jusqu'à 7. Les dégâts sur les créatures disparaissent.

![Le tour de l'adversaire : sa main est visible, la vôtre est cachée](images/07_tour_adverse.jpg)

### Ce que fait le jeu tout seul

Beaucoup d'étapes n'ont aucune décision à prendre. Le jeu les passe tout seul : entretien, pioche, début et fin du combat, dégâts, fin du tour. Vous n'avez la main qu'en **phase principale**, pour déclarer vos attaquants ou vos bloqueurs, et quand le jeu pose une question. Le bouton **Terminer la phase** en bas à droite vous fait avancer ; la ligne au-dessus du bouton dit où vous en êtes (« Alice : phase principale. Posez un terrain. »).

Si vous avez plus de 7 cartes en fin de tour, une fenêtre vous demande lesquelles défausser :

![Défausse de fin de tour](images/08_defausse.jpg)

## 5. Poser un terrain et produire du mana

Cliquez une carte de votre main : une fenêtre s'ouvre avec le texte de la carte et les actions possibles.

![Menu d'un terrain dans la main](images/02_menu_terrain.jpg)

« **Jouer ce terrain** » le pose sur le champ de bataille (une fois par tour). Ensuite, cliquez le terrain **en jeu** : une fenêtre propose d'obtenir du mana (W pour une plaine).

![Menu d'un terrain en jeu : obtenir du mana](images/03_menu_mana.jpg)

Le terrain **s'engage** (il se penche) et le mana apparaît dans la barre du joueur (« 1W » : une plaine). Le mana disparaît à chaque changement d'étape : produisez-le juste avant de lancer le sort.

![Terrain posé et engagé, 1 mana blanc disponible](images/04_terrain_pose_mana.jpg)

## 6. Lancer un sort

Cliquez la carte dans votre main, puis « **Lancer ce sort** ». Le coût est payé avec le mana disponible. Si les cibles sont nécessaires (détruire une créature…), le jeu vous propose les cibles autorisées.

![Menu d'une créature dans la main](images/09_menu_sort.jpg)

Le sort passe sur la **pile**, puis se résout : une créature arrive sur le champ de bataille. Ici, le Faucon des courants donne aussi 2 énergie en arrivant, car son texte dit « quand il arrive, vous gagnez {E}{E} ».

![La créature est en jeu, Alice a 2 énergie](images/10_creature_en_jeu.jpg)

La **pile** est la file des sorts et capacités qui attendent. Le dernier arrivé se résout le premier. Le jeu la résout seul ; cochez « S'arrêter sur la pile » dans **Options** si vous voulez répondre avec un éphémère.

### Quand le jeu refuse

Si une action n'est pas permise, une fenêtre dit pourquoi, avec le nom de la règle :

![Action refusée : mana insuffisant](images/05_refus.jpg)

## 7. Le combat

Une créature **ne peut pas attaquer le tour où elle arrive** (« mal d'invocation »), sauf si elle a la **célérité**. Au tour suivant :

1. Cliquez **Terminer la phase** en phase principale 1 : le jeu passe au combat et vous demande vos **attaquants**.
2. Cliquez vos créatures qui attaquent (elles sont entourées en jaune), puis **Attaquer (n)**. Une attaque engage la créature (sauf **vigilance**).

![Déclaration des attaquants : on clique les créatures](images/11_attaquants.jpg)

![Faucon choisi, bouton « Attaquer (1) »](images/12_attaquant_choisi.jpg)

3. L'adversaire déclare ses **bloqueurs** : il clique une de ses créatures, puis l'attaquant qu'elle bloque. Une créature qui n'est pas bloquée inflige ses dégâts à l'adversaire ; une créature bloquée et son bloqueur s'infligent leurs dégâts mutuellement. Une créature qui a reçu autant de dégâts que son endurance meurt.
4. Les dégâts sont infligés tout seuls. Ici Bob n'avait aucun bloqueur : il passe à 19 PV.

![Après le combat : Bob est à 19 PV](images/13_degats_combat.jpg)

Quelques mots-clés fréquents :

| Mot-clé | Effet |
|---|---|
| Vol | Ne peut être bloquée que par une créature qui vole ou a la portée |
| Portée | Peut bloquer une créature qui vole |
| Célérité | Peut attaquer dès son arrivée |
| Vigilance | N'est pas engagée en attaquant |
| Piétinement | Les dégâts en trop passent au joueur |
| Contact mortel | Tout dégât détruit la créature touchée |
| Lien de vie | Les dégâts infligés rendent autant de PV |
| Initiative | Frappe avant les autres ; **double initiative** : frappe deux fois |
| Menace | Ne peut pas être bloquée par une seule créature |
| Défenseur | Ne peut pas attaquer |

Kaladesh ajoute : l'**énergie** (un compteur de ressource que certaines cartes donnent et dépensent), la **fabrication** (à l'arrivée, des compteurs +1/+1 ou des jetons Servo, selon votre choix), les **véhicules** (« Piloter » : on engage des créatures dont la force totale atteint le chiffre demandé, et le véhicule est une créature jusqu'à la fin du tour).

## 8. Comprendre ce qui s'est passé

Le **journal** à droite note chaque événement. Un clic sur une ligne affiche la chaîne de causes : ici « Alice engage Plaine → Alice ajoute {W} à sa réserve ».

![Un clic sur le journal explique la cause](images/06_explication.jpg)

Les lignes en jaune sont les décisions de l'arbitre (règles du jeu) ; en rouge, les refus.

## 9. Un tour complet, pas à pas

Premier tour d'Alice (captures 01 à 04) :
1. Elle a 7 cartes. Elle clique une plaine, « Jouer ce terrain ».
2. Elle clique la plaine en jeu et prend du mana (facultatif ici : rien à lancer).
3. **Terminer la phase** deux fois : le tour passe à Bob (les étapes sans choix défilent seules).

Tour de Bob (capture 07) : il pioche, pose un terrain, puis termine la phase. S'il a trop de cartes, il défausse (capture 08).

Deuxième tour d'Alice : elle pose une deuxième plaine, engage les deux plaines (« 2W »), lance le Faucon (capture 09), qui arrive en jeu avec 2 énergie (capture 10).

Troisième tour d'Alice : le Faucon peut attaquer (captures 11 à 13).

## 10. Aide-mémoire

- Un seul terrain par tour ; le mana disparaît à chaque étape.
- Cliquer une carte de sa main = jouer ou lancer. Cliquer un terrain en jeu = du mana.
- **Terminer la phase** : de la phase principale 1 vers le combat, de la phase principale 2 vers le tour de l'autre joueur.
- Une créature qui vient d'arriver n'attaque pas.
- Pas d'attaque possible : le jeu saute le combat tout seul.
- Un refus s'explique : lisez la fenêtre rouge ou le journal.
- Options : voir la main adverse, répondre sur la pile, abandonner, nouvelle partie, bac à sable (pour essayer des cartes sans règles).

## 11. Comment se comparent les jeux en ligne

Magic Arena (le jeu officiel) fait un peu la même chose : il **passe automatiquement** les étapes où vous n'avez rien à jouer et propose un bouton pour passer, avec des « arrêts » réglables ; il **paie les coûts tout seul** (« auto-tap ») ; et des options pour automatiser l'ordre des capacités et la répartition des dégâts ([guide du jeu](https://mtgazone.com/playing-a-match/), [priorité](https://draftsim.com/mtg-priority/)). Ici, les étapes sans décision passent seules, mais **le mana se produit encore à la main** : c'est la piste d'amélioration la plus utile (payer automatiquement quand on lance un sort).

Ce que le jeu ne gère pas encore : une grande partie des **effets de cartes**. Sur les 264 cartes de Kaladesh, une quarantaine sont complètement gérées ; beaucoup de permanents sont jouables sans que toutes leurs capacités fonctionnent, et 69 sorts se résolvent sans effet (ils l'indiquent dans le journal : « L'effet de … n'est pas encore implémenté »). La commande `./archive/moteur_v1/build/rapport_cartes --liste` détaille carte par carte (pour le moteur v1, celui qui fait tourner le jeu aujourd'hui).

## 12. Comment le programme est organisé

Trois parties, qui se parlent par des appels simples :

- **Le moteur** (dossier `moteur/`, en C++ et CHR++) : il connaît les cartes, l'état de la partie et les règles. On lui demande une action (« jouer ce terrain ») ; il répond « accepté » avec ce qui s'est passé, ou « refusé » avec la règle. L'état de la partie est gardé en C++. À chaque action, il est recopié en faits dans un store CHR++ où toutes les règles du jeu s'appliquent et s'enchaînent, puis il est relu. Les règles sont dans `moteur/regles/`, un fichier par thème (terrains, combat…) ; tous les textes affichés sont dans `moteur/textes/`. Le fonctionnement est décrit dans `docs/modele_chr.md`, l'organisation des fichiers dans `docs/architecture_moteur.md`.
  Ce moteur est en construction. En attendant, le jeu tourne sur l'ancien moteur, archivé dans `archive/moteur_v1/` (règles en C++ dans `src/ArbitreBasique.cpp`, textes dans `src/Libelles.cpp`).
- **Le serveur** (dossier `backend/`) : il transforme les actions de la page en appels au moteur, et l'état de la partie en JSON. La liste des routes est dans `openapi.yaml`.
- **La page web** (dossier `frontend/`, en React) : l'affichage. Elle ne connaît aucune règle ; elle montre l'état, envoie les actions et affiche les refus. La liste des composants est dans `docs/composants_front.md`.

Pour l'ajout d'une règle, d'une carte ou d'un test, voir `docs/architecture_moteur.md`.

## Sources

- [Comment jouer à Magic (Wizards of the Coast)](https://magic.wizards.com/en/gameplay/how-to-play)
- [Playing a match, MTG Arena Zone](https://mtgazone.com/playing-a-match/)
- [Priority in Magic, Draftsim](https://draftsim.com/mtg-priority/)
- [Beginner's guide to MTG Arena](https://sites.google.com/view/asap-bg-to-mtga/playing-a-match)
