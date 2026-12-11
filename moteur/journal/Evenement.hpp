#pragma once

struct Evenement {
    int code = 0;
    int cause = -1;         // numéro d'événement ; -1 = action joueur
    int a = 0;              // valeurs a à d : sens selon code
    int b = 0;
    int c = 0;
    int d = 0;
};
