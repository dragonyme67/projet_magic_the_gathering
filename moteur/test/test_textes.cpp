#include <set>

#include "codes/Couleurs.hpp"
#include "codes/Etapes.hpp"
#include "codes/Evenements.hpp"
#include "codes/GenresDeChoix.hpp"
#include "codes/Refus.hpp"
#include "codes/Zones.hpp"
#include "test/Test.hpp"
#include "textes/Explication.hpp"
#include "textes/NomsDesCodes.hpp"
#include "textes/TextesDesEvenements.hpp"
#include "textes/TextesDesRefus.hpp"

static void chaqueRefusASonTexte() {
    std::set<std::string> cles;
    for (int refus = 0; refus < nombre_de_refus; refus++) {
        verifier(cleDuRefus(refus) != "?" && !cleDuRefus(refus).empty(), "clé du refus " + std::to_string(refus));
        verifier(!phraseDuRefus(refus, 0).empty(), "phrase du refus " + std::to_string(refus));
        cles.insert(cleDuRefus(refus));
    }
    verifier(cles.size() == nombre_de_refus, "clés de refus toutes différentes");
    verifier(phraseDuRefus(refus_mana_insuffisant, 2) == "Mana insuffisant : il manque 2 mana.", "valeur du refus dans phrase");
}

// tous objets et joueurs connus : un « ? » trahit un nom de valeur oublié
static void chaqueEvenementASaPhrase() {
    Etat etat = etatDeDepart();
    ajouterObjet(etat, fabriquerTerrain(), 0, zone_main);
    std::set<std::string> cles;
    for (int code = 0; code < nombre_d_evenements; code++) {
        Evenement evenement{code, -1, 0, 0, 0, 0};
        std::string phrase = phraseDeLEvenement(etat, evenement);
        verifier(cleDeLEvenement(code) != "?" && !phrase.empty(), "texte de l'événement " + std::to_string(code));
        verifier(phrase.find('?') == std::string::npos && phrase.find('{') == std::string::npos,
                 "valeurs nommées de l'événement " + std::to_string(code) + " : " + phrase);
        verifier(nomsDesValeurs(code).size() <= 4, "au plus quatre valeurs");
        cles.insert(cleDeLEvenement(code));
    }
    verifier(cles.size() == nombre_d_evenements, "clés d'événements toutes différentes");
}

static void phrasesAvecValeurs() {
    Etat etat = etatDeDepart();
    int plaine = ajouterObjet(etat, fabriquerTerrain(), 0, zone_main);
    verifier(phraseDeLEvenement(etat, Evenement{evenement_terrain_joue, -1, 0, plaine, 0, 0}) == "Alice joue Plaine.", "joueur et objet nommés");
    verifier(phraseDeLEvenement(etat, Evenement{evenement_mana_ajoute, -1, 1, couleur_vert, 1, 0}) ==
             "Bob ajoute 1 mana vert à sa réserve.", "couleur et quantité");
    verifier(phraseDeLEvenement(etat, Evenement{evenement_etape, -1, etape_pioche, 3, 0, 0}) == "Tour 3 : pioche.", "étape et tour");
    verifier(phraseDeLEvenement(etat, Evenement{evenement_refus, -1, refus_mana_insuffisant, 1, 0, 0}) ==
             "Refusé : Mana insuffisant : il manque 1 mana.", "refus et sa valeur");
}

static void nomsDesCodes() {
    for (int etape = 0; etape <= etape_nettoyage; etape++) {
        verifier(cleDEtape(etape) != "?" && cleDePhase(etape) != "?" && nomDEtape(etape) != "?", "étape " + std::to_string(etape));
    }
    for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) {
        verifier(symboleDeCouleur(couleur) != "?" && nomDeCouleur(couleur) != "?", "couleur " + std::to_string(couleur));
    }
    verifier(cleDeZone(zone_champ_de_bataille) == "champ_de_bataille", "clé de zone");
    for (int genre = 0; genre <= choix_fabrication; genre++) {
        verifier(cleDuGenreDeChoix(genre) != "?", "genre de choix " + std::to_string(genre));
    }
    verifier(nomDeCompteur(1, 1) == "+1/+1" && nomDeCompteur(-1, -1) == "-1/-1" && nomDeCompteur(0, 2) == "+0/+2", "compteurs");
    verifier(cleDEtape(-1) == "?" && cleDEtape(etape_nettoyage + 1) == "?", "code hors famille");
}

static void explicationRemonteLesCauses() {
    Etat etat = etatDeDepart();
    int plaine = ajouterObjet(etat, fabriquerTerrain(), 0, zone_champ_de_bataille);
    Journal journal;
    journal.ajouter(evenement_debut_de_partie, -1);
    int engage = journal.ajouter(evenement_engage, -1, plaine);
    int mana = journal.ajouter(evenement_mana_ajoute, engage, 0, couleur_blanc, 1);
    verifier(chaineDesCauses(journal, mana) == std::vector<int>{engage, mana}, "chaîne de la cause à l'événement");
    verifier(explication(etat, journal, mana) == "Plaine est engagé. → Alice ajoute 1 mana blanc à sa réserve.", "chaîne en phrases");
    verifier(chaineDesCauses(journal, 9).empty(), "numéro inconnu : chaîne vide");
}

int main() {
    chaqueRefusASonTexte();
    chaqueEvenementASaPhrase();
    phrasesAvecValeurs();
    nomsDesCodes();
    explicationRemonteLesCauses();
    return 0;
}
