#pragma once

#include <string>

#include "magic/Action.hpp"
#include "magic/Etat.hpp"
#include "magic/Journal.hpp"

namespace magic {

std::string executer(Etat& etat, Journal& journal, JoueurId joueur, const Action& action);

}
