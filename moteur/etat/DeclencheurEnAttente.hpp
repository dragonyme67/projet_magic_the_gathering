#pragma once

// 603.2 : capacité déclenchée, mise sur la pile la prochaine fois qu'un joueur reçoit la priorité
struct DeclencheurEnAttente {
    int source = 0;
    int capacite = 0;                       // rang dans Carte::capacites
    int controleur = 0;
};
