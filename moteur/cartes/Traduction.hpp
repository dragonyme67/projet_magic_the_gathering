#pragma once

#include <string>
#include <vector>


std::vector<int> typesDeLaLigne(const std::string& ligneType);
std::vector<std::string> mots(const std::string& texte);
std::vector<int> codesDesMotsCles(const std::vector<std::string>& motsCles);
bool codeDeLaCouleur(const std::string& symbole, int& code);
