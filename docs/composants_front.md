# Interface de jeu : composants

Page `/jeu` = `frontend/src/pages/Jeu.tsx` (le chef d'orchestre : état de la partie, appels au serveur, passages automatiques). Les composants sont dans `frontend/src/components/`.

## Ce que voit le joueur

```
┌ Accueil · Catalogue · Jeu ───────────────────────────────────────────────┐
│ PV Alice │ ┌ GUIDE : ce qu'il faut faire + boutons ───────────┐ │ Pile    │
│ PV Bob   │ │ Alice (joueur 0) : en-tête, main, pioche, cimetière│ │         │
│ Tour/étape│ │ champ de bataille d'Alice                         │ │ Journal │
│ Options  │ │ champ de bataille de Bob                          │ │ (clic → │
│ Nouvelle │ │ Bob (joueur 1) : main, pioche, cimetière, en-tête │ │ explic.)│
└──────────┴──┴──────────────────────────────────────────────────┴─┴─────────┘
```
Les joueurs gardent leur place (Alice en haut, Bob en bas, comme avant). Seule la main du joueur qui doit agir est visible (case « Voir la main de l'autre joueur » dans Options).

## Déroulé d'une partie

1. « Nouvelle partie » (Options) ouvre `ChoixDecksComponent` : un deck par joueur (le dernier choix est gardé dans le navigateur), et « Importer un deck » (liste collée ou fichier `.txt` / `.json`). Puis chaque joueur reçoit 7 cartes au hasard, Alice commence. Pas de mulligan (il existe dans le moteur et se demande avec `POST /api/jeu?complet=1`, mais l'interface ne l'offre pas).
2. Les étapes où personne n'a de décision (entretien, pioche, début et fin du combat, dégâts, fin du tour) passent **toutes seules**. On s'arrête aux phases principales et quand une décision est demandée.
3. En phase principale : cliquer une carte de la main (jouer un terrain, lancer un sort), cliquer ses terrains en jeu (mana). Le bandeau d'aide le dit.
4. « Aller au combat » (phase principale 1) : on déclare ses attaquants s'il y en a ; l'adversaire déclare ses bloqueurs ; les dégâts se passent seuls.
5. « Terminer le tour » : le jeu avance jusqu'au début du tour de l'adversaire (sans attaque si on n'a pas encore attaqué).
6. La pile (sorts et capacités) se résout toute seule après chaque action. La case « S'arrêter sur la pile » permet de répondre avec un éphémère.

## Composants

| Fichier | Nouveau ? | Rôle |
|---|---|---|
| `pages/Jeu.tsx` | réécrit | état, appels API, passages automatiques (`automatique()`), clics sur les cartes, déclarations d'attaquants et de bloqueurs |
| `GuideComponent` | **nouveau** | le bandeau en haut : une phrase qui dit quoi faire, et les boutons « Aller au combat », « Terminer le tour », « Résoudre » |
| `InfoPartieComponent` | réécrit | colonne de gauche : vie des deux joueurs, tour, étape, bouton « Nouvelle partie » ; le reste dans le menu « Options » |
| `JoueurComponent` | réécrit | la zone d'un joueur : en-tête (PV, énergie, mana), champ de bataille, main, **pioche**, cimetière, exil |
| `CarteJeuComponent` | **nouveau** | une carte en jeu : image, engagée/inclinée, force/endurance, dégâts, compteurs, jeton, « attaque/bloque », aperçu au survol (remplace `ListeCarteComponent`) |
| `MenuCarteComponent` | **nouveau** | la fenêtre qui s'ouvre au clic sur une carte : jouer, lancer (X, mode), mana, capacités, piloter |
| `CiblesComponent` | **nouveau** | choisir les cibles d'un sort ou d'une capacité (le serveur donne les cibles légales) |
| `ChoixComponent` | **nouveau** | les décisions du moteur : défausse, surveillance, oui/non, fabrication, ordre des déclencheurs, règle des légendes |
| `RefusComponent` | **nouveau** | la fenêtre « Action refusée » : la raison, la règle, le numéro de règle officielle |
| `PileComponent` | **nouveau** | colonne de droite : la pile (sort ou capacité, cibles, X) et les capacités qui attendent |
| `PanneauComponent` | **nouveau** | cadre commun des trois blocs de la colonne de droite (pile, journal, tour du joueur) : bandeau de titre et contenu |
| `JournalComponent` | **nouveau** | colonne de droite : le journal ; un clic montre la chaîne de causes de l'événement ; « dépiler les traces » montre les faits ajoutés par le joueur, les règles CHR++ déclenchées (les répétitives repliées) et le bilan des faits ajoutés ou retirés (`TracesComponent`) |
| `ModalComponent` | **nouveau** | le cadre commun des fenêtres ci-dessus |
| `CarteComponent` | inchangé | utilisé par le catalogue |
| `api.ts` | **nouveau** | les appels au serveur (une fonction par type d'appel) |
| `interfaces/Partie.ts` | étendu | les types de la réponse du serveur |

Supprimés : `BibliothequeComponent` (la pioche est maintenant dans `JoueurComponent`), `ListeCarteComponent`, `PileFaceVisibleComponent` (remplacés par `CarteJeuComponent` et `JoueurComponent`).

## Pour simplifier encore

- Fusionner `CiblesComponent` et `ChoixComponent` (deux listes à cocher) ;
- supprimer le menu « Options » une fois qu'on n'a plus besoin du bac à sable ;
- retirer le journal et la pile si l'explication n'est pas utile en jeu normal (ils servent surtout à montrer l'arbitre).
