#pragma once

#include <string>
#include <vector>


std::vector<int> typesDeLaLigne(const std::string& ligneType);
std::vector<std::string> mots(const std::string& texte);
std::vector<int> codesDesMotsCles(const std::vector<std::string>& motsCles);
bool codeDeLaCouleur(const std::string& symbole, int& code);
// mot-clé écrit en minuscules (« first strike ») ; false si inconnu
bool codeDuMotCle(const std::string& nom, int& code);

// outils de lecture du texte oracle
std::string minuscules(const std::string& texte);
std::string sansRappel(const std::string& texte);           // sans « (…) »
bool commencePar(const std::string& texte, const std::string& debut);
bool finitPar(const std::string& texte, const std::string& fin);
int lireNombre(const std::string& mot);                     // « a », « two », « 3 » ; -1 sinon
std::vector<std::string> decouper(const std::string& texte, const std::string& separateur);
