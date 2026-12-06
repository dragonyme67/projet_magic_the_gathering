#include "Test.hpp"

static void testSurveillance() {
    magic::Partie partie(creerDecks(), 1);
    const std::vector<magic::ObjetId> avant = partie.etat().joueurs[0].zone(magic::Zone::Bibliotheque);
    const magic::ObjetId dessus = avant[2];
    const magic::ObjetId milieu = avant[1];

    partie.modeBac(true);
    magic::Resultat demande = partie.appliquer(0, magic::Action::surveiller(2));
    partie.modeBac(false);
    verifier(demande.evenements.back().regle == "choix_surveillance", "événement choix_surveillance");
    verifier(partie.etat().choix.actif && partie.etat().choix.options.size() == 2 && partie.etat().choix.options[0] == dessus, "les deux cartes du dessus sont proposées, la première en tête");
    verifier(partie.etat().choix.min == 0 && partie.etat().choix.max == 2, "de 0 à 2 cartes au fond");

    verifier(partie.appliquer(0, magic::Action::passerPriorite()).regle == "choix_en_attente", "rien d'autre tant que le choix n'est pas fait");
    verifier(partie.appliquer(1, magic::Action::choisir({dessus})).regle == "pas_a_vous_de_choisir", "ce n'est pas à Bob de choisir");
    verifier(partie.appliquer(0, magic::Action::choisir({avant[0]})).regle == "choix_hors_options", "une carte non proposée est refusée");
    verifier(partie.appliquer(0, magic::Action::choisir({dessus, dessus})).regle == "choix_hors_options", "pas de doublon");
    verifier(partie.appliquer(0, magic::Action::choisir({1, 2, 3})).regle == "choix_hors_options", "trois cartes non proposées");

    magic::Resultat fait = partie.appliquer(0, magic::Action::choisir({dessus}));
    verifier(fait.accepte && fait.evenements[0].regle == "choix_fait" && fait.evenements[1].regle == "surveillance_fond", "choix_fait puis surveillance_fond");
    verifier(fait.evenements[0].cause == demande.evenements.back().id, "le choix a pour cause la demande");
    const std::vector<magic::ObjetId>& apres = partie.etat().joueurs[0].zone(magic::Zone::Bibliotheque);
    verifier(apres.front() == dessus && apres.back() == milieu && apres.size() == 3, "la carte choisie est au fond, l'autre reste dessus");
    verifier(!partie.etat().choix.actif && partie.etat().joueurAttendu == 0, "plus de choix en attente");
    verifier(partie.appliquer(0, magic::Action::choisir({})).regle == "aucun_choix", "plus de choix à faire");
}

static void testSurveillanceRienAuFond() {
    magic::Partie partie(creerDecks(), 1);
    partie.modeBac(true);
    partie.appliquer(0, magic::Action::surveiller(1));
    partie.modeBac(false);
    const magic::ObjetId dessus = partie.etat().joueurs[0].zone(magic::Zone::Bibliotheque).back();
    verifier(partie.appliquer(0, magic::Action::choisir({})).accepte, "on peut ne rien mettre au fond");
    verifier(partie.etat().joueurs[0].zone(magic::Zone::Bibliotheque).back() == dessus, "la carte reste dessus");
}

static void testNombreDeCartes() {
    magic::Partie partie(creerDecks(), 1);
    partie.modeBac(true);
    partie.appliquer(0, magic::Action::piocher());
    partie.appliquer(0, magic::Action::piocher());
    partie.modeBac(false);
    allerEn(partie, magic::Etape::Fin);
    avancerEtape(partie);
    const std::vector<magic::ObjetId> main = partie.etat().joueurs[0].zone(magic::Zone::Main);

    magic::Resultat trop = partie.appliquer(0, magic::Action::choisir({main[0]}));
    verifier(trop.regle == "choix_nombre" && trop.parametres.at("min") == 2 && trop.parametres.at("max") == 2, "il faut exactement 2 cartes");
    verifier(trop.refus == "Il faut choisir entre 2 et 2 élément(s).", "texte : " + trop.refus);
    verifier(partie.appliquer(0, magic::Action::choisir({main[0], magic::kAucunObjet})).regle == "choix_hors_options", "identifiant inconnu");
    verifier(partie.appliquer(1, magic::Action::passerPriorite()).regle == "choix_en_attente", "Bob non plus ne peut rien faire");
    verifier(partie.appliquer(0, magic::Action::choisir({main[0], main[1]})).accepte, "la bonne défausse passe");
}

int main() {
    testSurveillance();
    testSurveillanceRienAuFond();
    testNombreDeCartes();
    return resumer();
}
