#include "journal/Journal.hpp"

int Journal::ajouter(int code, int cause, int a, int b, int c, int d) {
    int numero = evenements.size();
    evenements.push_back(Evenement{code, cause, a, b, c, d});
    return numero;
}

void Journal::annulerDepuis(int numero) {
    while (numero < evenements.size()) {
        evenements.pop_back();
    }
}
