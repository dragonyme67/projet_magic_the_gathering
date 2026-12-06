#pragma once

#include "magic/Etat.hpp"

namespace magic {

enum class GenreElement { Sort, CapaciteActivee, CapaciteDeclenchee };

struct ElementPile {
    GenreElement genre = GenreElement::Sort;
    ObjetId source = kAucunObjet;
    JoueurId controleur = 0;
};

}
