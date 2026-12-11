#include <vector>

#include "partie/Hasard.hpp"
#include "test/Test.hpp"

static void tirageEntreZeroEtMax() {
    Hasard hasard(3);
    for (int i = 0; i < 100; i++) {
        int tirage = hasard.tirer(6);
        verifier(tirage >= 0 && tirage < 6, "tirage entre 0 et max - 1");
    }
}

static void memeGraineMemesTirages() {
    Hasard premier(42);
    Hasard second(42);
    for (int i = 0; i < 20; i++) {
        verifier(premier.tirer(1000) == second.tirer(1000), "même graine, mêmes tirages");
    }
}

static void copieTireCommeOriginal() {
    Hasard original(42);
    original.tirer(1000);
    Hasard copie = original;
    verifier(copie.tirer(1000) == original.tirer(1000), "copie tire comme original");
}

static void copieTireSansChangerOriginal() {
    Hasard original(42);
    Hasard reference(42);
    Hasard copie = original;
    copie.tirer(1000);
    copie.tirer(1000);
    verifier(original.tirer(1000) == reference.tirer(1000), "copie tire sans changer original");
}

static std::vector<int> unAVingt() {
    std::vector<int> objets;
    for (int i = 1; i <= 20; i++) {
        objets.push_back(i);
    }
    return objets;
}

static void melangeGardeMemesObjets() {
    std::vector<int> objets = unAVingt();
    Hasard hasard(5);
    hasard.melanger(objets);
    verifier(objets.size() == 20, "mélange garde nombre d'objets");
    for (int valeur = 1; valeur <= 20; valeur++) {
        int fois = 0;
        for (int objet : objets) {
            if (objet == valeur) {
                fois++;
            }
        }
        verifier(fois == 1, "mélange garde chaque objet une fois");
    }
    verifier(objets != unAVingt(), "mélange change ordre");
}

static void memeGraineMemeMelange() {
    std::vector<int> premiers = unAVingt();
    std::vector<int> seconds = unAVingt();
    Hasard premier(9);
    Hasard second(9);
    premier.melanger(premiers);
    second.melanger(seconds);
    verifier(premiers == seconds, "même graine, même mélange");
}

int main() {
    tirageEntreZeroEtMax();
    memeGraineMemesTirages();
    copieTireCommeOriginal();
    copieTireSansChangerOriginal();
    melangeGardeMemesObjets();
    memeGraineMemeMelange();
    return 0;
}
