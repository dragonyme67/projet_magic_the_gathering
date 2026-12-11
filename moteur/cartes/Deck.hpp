#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cartes/Carte.hpp"

struct Deck {
    std::string joueur;                     
    std::vector<std::shared_ptr<const Carte>> cartes; 
};
