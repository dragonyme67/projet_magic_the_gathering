// compilé sans chemin d'inclusion CHR++ : backend ne doit jamais voir store
#include "actions/Action.hpp"
#include "etat/Caracteristiques.hpp"
#include "etat/Etat.hpp"
#include "etat/Joueur.hpp"
#include "etat/Objet.hpp"
#include "journal/Evenement.hpp"
#include "journal/Journal.hpp"
#include "partie/Hasard.hpp"
#include "partie/MiseEnPlace.hpp"
#include "partie/Partie.hpp"
#include "partie/Resultat.hpp"

int main() {
    Partie partie{Etat{}};
    return partie.etat().objets.empty() ? 0 : 1;
}
