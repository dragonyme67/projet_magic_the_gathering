#include "cartes/Equipage.hpp"

#include "ReglesREGLES.hh"
#include "cartes/Cout.hpp"
#include "cartes/Traduction.hpp"
#include "codes/GenresDEffets.hpp"
#include "codes/Sujets.hpp"
#include "store/Projection.hpp"

Equipage::Equipage(int force) : force_(force) {}

void Equipage::projeter(int objet, int numero, REGLES& store) const {
    store.equipage(objet, numero, force_);
    Effet effet;
    effet.genre = effet_devenir_creature;
    effet.sujet = sujet_source;
    projeterEffets(objet, numero, {effet}, store);
}

int Equipage::force() const {
    return force_;
}

std::shared_ptr<const Equipage> lireEquipage(const std::string& ligne) {
    const std::string debut = "Crew ";
    if (!commencePar(ligne, debut) || !estUnNombre(ligne.substr(debut.size()))) {
        return nullptr;
    }
    return std::make_shared<const Equipage>(std::stoi(ligne.substr(debut.size())));
}
