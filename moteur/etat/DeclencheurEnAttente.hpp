#pragma once

struct DeclencheurEnAttente {
    int source = 0;
    int capacite = 0;
    int controleur = 0;
    int cause = -1;                         // objet ou nombre transmis par l'événement
};
