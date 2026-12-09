#include "magic/Cout.hpp"

namespace magic {

int Cout::total(int valeurX) const {
    int somme = generique + x * valeurX + static_cast<int>(hybrides.size());
    for (int quantite : couleurs) somme += quantite;
    return somme;
}

static bool estUnNombre(const std::string& texte) {
    if (texte.empty()) return false;
    for (char c : texte) {
        if (c < '0' || c > '9') return false;
    }
    return true;
}

Cout analyserCout(const std::string& texte) {
    Cout cout;
    // carte à deux faces ou scindée : « {1}{R} // {2}{U} » n'est pas un seul coût
    if (texte.find("//") != std::string::npos) {  // npos = introuvable
        cout.reconnu = false;
        cout.symbolesInconnus.push_back("//");
    }
    const int taille = texte.size();
    int i = 0;
    while (i < taille) {
        if (texte[i] != '{') {
            ++i;
            continue;
        }
        int fin = i + 1;
        while (fin < taille && texte[fin] != '}') ++fin;
        const std::string symbole = texte.substr(i + 1, fin - i - 1);
        i = fin + 1;

        Mana mana = Mana::Nombre;
        if (symbole == "T") {
            cout.engager = true;
        } else if (symbole == "E") {
            ++cout.energie;
        } else if (symbole == "X") {
            ++cout.x;
        } else if (manaDepuisSymbole(symbole, mana)) {
            ++cout.couleurs[static_cast<int>(mana)];
        } else if (symbole.size() == 3 && symbole[1] == '/' && manaDepuisSymbole(symbole.substr(0, 1), mana) && manaDepuisSymbole(symbole.substr(2, 1), mana)) {
            Hybride hybride;
            manaDepuisSymbole(symbole.substr(0, 1), hybride.a);
            manaDepuisSymbole(symbole.substr(2, 1), hybride.b);
            cout.hybrides.push_back(hybride);
        } else if (estUnNombre(symbole)) {
            cout.generique += std::stoi(symbole);
        } else {
            cout.reconnu = false;
            cout.symbolesInconnus.push_back("{" + symbole + "}");
        }
    }
    return cout;
}
static std::vector<int> besoinParCouleur(const Cout& cout, int masque) {
    std::vector<int> besoin = cout.couleurs;
    const int nombre = cout.hybrides.size();
    for (int i = 0; i < nombre; ++i) {
        const Mana choisie = (masque >> i) & 1 ? cout.hybrides[i].b : cout.hybrides[i].a;
        ++besoin[static_cast<int>(choisie)];
    }
    return besoin;
}

bool payerCout(const std::vector<int>& reserve, const Cout& cout, int valeurX, std::vector<int>& depense, int& manque) {
    const int generique = cout.generique + cout.x * valeurX;
    const int combinaisons = 1 << cout.hybrides.size();
    int meilleurManque = -1;

    for (int masque = 0; masque < combinaisons; ++masque) {
        const std::vector<int> besoin = besoinParCouleur(cout, masque);
        std::vector<int> reste = reserve;
        int manqueCouleurs = 0;
        for (int i = 0; i < kNbMana; ++i) {
            if (besoin[i] > reste[i]) manqueCouleurs += besoin[i] - reste[i];
            reste[i] -= besoin[i] < reste[i] ? besoin[i] : reste[i];
        }
        int disponible = 0;
        for (int quantite : reste) disponible += quantite;
        const int manqueGenerique = generique > disponible ? generique - disponible : 0;

        if (manqueCouleurs + manqueGenerique == 0) {
            depense = besoin;
            int aPayer = generique;
            // le mana incolore d'abord, puis les autres couleurs dans l'ordre
            for (int k = 0; k < kNbMana && aPayer > 0; ++k) {
                const int i = (static_cast<int>(Mana::Incolore) + k) % kNbMana;
                const int pris = reste[i] < aPayer ? reste[i] : aPayer;
                depense[i] += pris;
                aPayer -= pris;
            }
            manque = 0;
            return true;
        }
        const int manqueTotal = manqueCouleurs + manqueGenerique;
        if (meilleurManque < 0 || manqueTotal < meilleurManque) meilleurManque = manqueTotal;
    }
    manque = meilleurManque;
    return false;
}

bool depenseValide(const std::vector<int>& reserve, const Cout& cout, int valeurX, const std::vector<int>& depense) {
    if (static_cast<int>(depense.size()) != kNbMana) return false;
    int somme = 0;
    for (int i = 0; i < kNbMana; ++i) {
        if (depense[i] < 0 || depense[i] > reserve[i]) return false;
        somme += depense[i];
    }
    if (somme != cout.total(valeurX)) return false;

    const int combinaisons = 1 << cout.hybrides.size();
    for (int masque = 0; masque < combinaisons; ++masque) {
        const std::vector<int> besoin = besoinParCouleur(cout, masque);
        bool couvre = true;
        for (int i = 0; i < kNbMana; ++i) {
            if (depense[i] < besoin[i]) couvre = false;
        }
        if (couvre) return true;
    }
    return false;
}

}
