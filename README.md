# Projet Magic

Changer la manière dont est stocké le deck /!\

Installer :
sudo apt install libjsoncpp-dev

Lancer avec Docker (frontend sur :5173, backend sur :8080) :

    docker compose up -d
    docker compose down

Lancer moteur jeu :
    
    cmake -S moteur -B moteur/build && cmake --build moteur/build
    ./moteur/build/console_moteur
## Règles de Magic suivies par le moteur

- Version des Comprehensive Rules : **19 juin 2026** (la plus récente trouvée au démarrage de l'étape 10). Les numéros « CR » des événements sont indicatifs.
- Simplifications : mulligan de Londres, pas de couches (613), une seule personne joue les deux camps, deux joueurs.
- Combat : l'ordre d'assignation des dégâts n'existe plus (règles 2024) ; l'attaquant répartit librement ses dégâts entre les bloqueurs avec l'action `RepartirDegats` avant l'étape des dégâts, sinon la répartition est automatique (létal au premier bloqueur, le reste au dernier ; avec le piétinement, le surplus va au joueur).

Lancer le jeu à la main (depuis la racine du projet) :

    cd backend && ./build/backend        # le serveur écoute sur le port 8080 (variable PORT pour en changer)
    cd frontend && npm run dev           # puis http://localhost:5173/jeu

Le chemin de la base dans `backend/config.json` est relatif : lancer le serveur depuis `backend/`.
Interface de jeu : voir `docs/composants_front.md`.
