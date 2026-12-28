// cartes retenues pendant la résolution d'un élément de pile, et lien d'une carte exilée
#pragma once

const int role_vue = 0;                     // regardée, pas choisie
const int role_choisie = 1;
const int role_meulee = 2;
const int role_part = 3;                    // cible d'une part de dégâts ou de marqueurs (-1 - joueur pour un joueur)

const int lien_jusqu_au_depart = 0;         // revient quand la source quitte le champ de bataille
const int lien_exilee_avec = 1;             // « exiled with this »
