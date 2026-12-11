#include "partie/Hasard.hpp"

#include <cstdlib>
#include <mutex>


static std::mutex verrou;

Hasard::Hasard(unsigned graine) : graine_(graine) {}


int Hasard::tirer(int max) {
    std::lock_guard<std::mutex> garde(verrou);
    std::srand(graine_ + tirages_);
    tirages_++;
    return std::rand() % max;
}




void Hasard::melanger(std::vector<int>& objets) {
    for (int i = objets.size() - 1; i > 0; i--) {
        int j = tirer(i + 1);
        int echange = objets[i];
        objets[i] = objets[j];
        objets[j] = echange;
    }
}
