```
Game : lance une partie avec seed + Options, point d'entrée (console, backend)
    -> appliquer(joueur, action) : délègue à Partie
    -> sauvegarde = seed + options + actions ; reprendre = rejoue les actions

Partie : gère une partie
    -> appliquer une action : valider -> executer -> stabiliser
    -> historiser (vecteur ActionJouee), même si refusée
    -> journal = détail de ce qui s'est passé, texte de chaque événement fourni par l'Explicateur (refus compris)

Etat : tout ce qui décrit la partie à un instant (joueurs, objets, pile, combat, tour, étape, choix en attente)
    -> aucune règle, que des opérations de base (deplacer, piocher...)

Objet : un exemplaire d'une Carte en jeu (zone, engagé, dégâts, compteurs)
Carte : données imprimées, immuables
Joueur : vie, énergie, réserve de mana, zones (listes d'ObjetId)
Action : ce qu'un joueur demande (peut être refusé)

Arbitre : les règles (interface)
    -> valider : action permise ? sinon nom de la règle refusée
    -> reagir : déclencheurs, lien de vie, dégâts de combat
    -> verifierEtat : morts, défaite, légendes
    -> resoudre : effet d'un sort / capacité
    -> ArbitreBasique = règles en C++ (actuel), ArbitreChr = futur CHR++

Operation : seul moyen d'écrire dans l'Etat
    -> chaque primitive modifie l'état PUIS écrit un Evenement

Executeur : traduit une Action validée en appels à Operation, gère le déroulement du tour et la priorité

Evenement : un fait (type, règle, paramètres, cause, texte)
    -> cause = événement qui l'a provoqué
Journal : liste des Evenement
Explicateur : événement -> phrase (gabarits), remonte la chaîne des causes

Capacite, Cout, Ciblage : lisent le texte de la carte (capacités, coût, cibles)
ScriptCarte / Registre : effet écrit à la main pour une carte
Couverture : carte implémentée, partielle ou non
```
