#include "Test.hpp"

#include <fstream>

#include "magic/Explicateur.hpp"

static bool aUnGabarit(const std::string& regle) {
    return magic::Explicateur::aUnGabarit(regle);
}

// noms écrits avant « @ » dans Regles.chrpp
static std::vector<std::string> reglesDuChr() {
    std::vector<std::string> noms;
    std::ifstream fichier(std::string(RACINE_MOTEUR) + "/regles/Regles.chrpp");
    std::string ligne;
    while (std::getline(fichier, ligne)) {
        const int taille = ligne.size();
        for (int i = 0; i < taille; ++i) {
            if (ligne[i] != '@') continue;
            int fin = i;
            while (fin > 0 && ligne[fin - 1] == ' ') --fin;
            int debut = fin;
            while (debut > 0 && ligne[debut - 1] != ' ') --debut;
            noms.push_back(ligne.substr(debut, fin - debut));
            break;
        }
    }
    return noms;
}

static void testChaineDeCauses() {
    magic::Partie partie(creerDecksDeTerrains("Basic Land — Plains", "({T}: Add {W}.)"), 1);
    allerEn(partie, magic::Etape::Principale1);
    const magic::ObjetId terrain = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];
    const std::string nom = partie.etat().objets[terrain].carte->nomAffiche();

    magic::Resultat jouer = partie.appliquer(0, magic::Action::jouerTerrain(terrain));
    verifier(jouer.evenements[0].texte == "Alice joue " + nom + ".", "phrase de jouer_terrain : " + jouer.evenements[0].texte);
    verifier(jouer.evenements[0].cr == "305.1", "numéro de règle de jouer_terrain");

    magic::Resultat mana = partie.appliquer(0, magic::Action::activerCapaciteMana(terrain));
    const int dernier = mana.evenements[1].id;
    verifier(magic::Explicateur::chaine(partie.journal(), dernier).size() == 2, "la chaîne du mana compte 2 événements");
    verifier(magic::Explicateur::explication(partie.journal(), dernier) == "Alice engage " + nom + ". → Alice ajoute {W} à sa réserve.",
             "explication du mana : " + magic::Explicateur::explication(partie.journal(), dernier));
}

static void testChaineFinDuTour() {
    magic::Partie partie(creerDecks(), 1);
    allerEn(partie, magic::Etape::Fin);
    magic::Resultat fin = partie.appliquer(0, magic::Action::finDePhase());
    partie.appliquer(1, magic::Action::finDePhase());
    const magic::Evenement& pioche = partie.journal().back();
    verifier(pioche.regle == "piocher", "Bob pioche");
    const std::string explication = magic::Explicateur::explication(partie.journal(), pioche.id);
    verifier(explication == "Bob termine l'étape entretien. → Tour 2 de Bob : étape pioche. → Bob pioche " + partie.etat().objets[pioche.parametres.at("objet")].carte->nomAffiche() + ".",
             "chaîne de la pioche : " + explication);
}

static void testRefusJournalise() {
    magic::Partie partie(creerDecks(), 1);
    const int avant = partie.journal().size();

    magic::Resultat refus = partie.appliquer(1, magic::Action::finDePhase());
    verifier(!refus.accepte && refus.refus == "Ce n'est pas votre tour.", "texte du refus");
    verifier(static_cast<int>(partie.journal().size()) == avant + 1, "le refus est dans le journal");
    const magic::Evenement& evenement = partie.journal().back();
    verifier(evenement.regle == "pas_son_tour" && evenement.type == "refus" && evenement.source == "arbitre", "règle, type et source du refus");
    verifier(evenement.parametres.at("joueur") == 1, "paramètre joueur : Bob");
    verifier(refus.evenements.size() == 1 && refus.evenements[0].id == evenement.id, "le refus fait partie du résultat");
}

static void testTousLesEvenementsOntUnTexte() {
    magic::Partie partie(creerDecksDeTerrains("Basic Land — Plains", "({T}: Add {W}.)"), 1);
    allerEn(partie, magic::Etape::Principale1);
    const magic::ObjetId terrain = partie.etat().joueurs[0].zone(magic::Zone::Main)[0];
    partie.appliquer(0, magic::Action::jouerTerrain(terrain));
    partie.appliquer(0, magic::Action::activerCapaciteMana(terrain));
    partie.appliquer(0, magic::Action::finDePhase());
    partie.modeBac(true);
    partie.appliquer(0, magic::Action::deplacer(terrain, magic::Zone::Cimetiere));
    partie.appliquer(0, magic::Action::changerVie(1, -2));
    partie.appliquer(0, magic::Action::engager(terrain));
    partie.appliquer(0, magic::Action::finDuTour());

    for (const magic::Evenement& evenement : partie.journal()) {
        verifier(!evenement.texte.empty(), "texte non vide : " + evenement.regle);
        verifier(evenement.texte.find("?") == std::string::npos, "paramètre manquant : " + evenement.texte);  // npos = introuvable
        verifier(evenement.texte.find("sans gabarit") == std::string::npos, "gabarit manquant : " + evenement.regle);
    }
}

static void testCouvertureDesGabarits() {
    verifier(!aUnGabarit("regle_qui_n_existe_pas"), "une règle inconnue n'a pas de gabarit");

    for (const std::string& regle : magic::ArbitreBasique::regles()) verifier(aUnGabarit(regle), "gabarit manquant (arbitre) : " + regle);
    for (const std::string& regle : magic::Effets::regles()) verifier(aUnGabarit(regle), "gabarit manquant (primitive) : " + regle);

    const std::vector<std::string> chr = reglesDuChr();
    verifier(chr.size() >= 10, "Regles.chrpp est lu");
    for (const std::string& regle : chr) verifier(aUnGabarit(regle), "gabarit manquant (chrpp) : " + regle);
}

int main() {
    testChaineDeCauses();
    testChaineFinDuTour();
    testRefusJournalise();
    testTousLesEvenementsOntUnTexte();
    testCouvertureDesGabarits();
    return resumer();
}
