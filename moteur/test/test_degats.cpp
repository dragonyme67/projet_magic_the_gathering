#include "ReglesREGLES.hh"
#include "codes/Evenements.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Zones.hpp"
#include "store/Projection.hpp"
#include "test/Test.hpp"

// une source inflige N dégâts à un joueur ou à un objet, hors combat
static Relecture infliger(const Etat& etat, int source, bool aUnJoueur, int cible, int quantite, Journal& journal) {
    Hasard hasard(1);
    Relecture relecture(etat);
    chr::Shared_obj<REGLES> store = REGLES::create(journal, hasard, relecture);
    projeter(etat, *store);
    if (aUnJoueur) {
        store->infliger_joueur(source, cible, quantite, -1);
    } else {
        store->infliger_objet(source, cible, quantite, -1);
    }
    store->relire();
    return relecture;
}

static int ajouterCreature(Etat& etat, int joueur, int force, int endurance, const std::vector<int>& motsCles) {
    return ajouterObjet(etat, fabriquerCreature(force, endurance, motsCles), joueur, zone_champ_de_bataille);
}

static void joueurPerdDesPointsDeVie() {
    Etat etat = etatDeDepart();
    int source = ajouterCreature(etat, 0, 3, 3, {});
    Journal journal;
    Relecture relecture = infliger(etat, source, true, 1, 3, journal);
    verifier(relecture.etat().joueurs[1].vie == 17, "Bob à 17");
    const Evenement& evenement = journal.evenements.back();
    verifier(evenement.code == evenement_degats_joueur && evenement.a == source && evenement.b == 1 && evenement.c == 3, "dégâts au joueur notés");
}

static void creatureMarqueeDesDegats() {
    Etat etat = etatDeDepart();
    int source = ajouterCreature(etat, 0, 2, 2, {});
    int cible = ajouterCreature(etat, 1, 1, 5, {});
    Journal journal;
    verifier(infliger(etat, source, false, cible, 2, journal).etat().objets[cible].degatsMarques == 2, "deux dégâts marqués");
    etat.objets[cible].degatsMarques = 1;
    verifier(infliger(etat, source, false, cible, 2, journal).etat().objets[cible].degatsMarques == 3, "dégâts ajoutés aux précédents");
    verifier(journal.evenements.back().code == evenement_degats_objet && journal.evenements.back().b == cible, "dégâts à la créature notés");
}

static void zeroDegatNInfligeRien() {
    Etat etat = etatDeDepart();
    int source = ajouterCreature(etat, 0, 0, 2, {mot_cle_lien_de_vie, mot_cle_contact_mortel});
    int cible = ajouterCreature(etat, 1, 1, 5, {});
    Journal journal;
    Relecture relecture = infliger(etat, source, false, cible, 0, journal);
    verifier(relecture.etat().objets[cible].degatsMarques == 0 && !relecture.etat().objets[cible].blesseParContactMortel, "aucun dégât");
    verifier(relecture.etat().joueurs[0].vie == 20 && journal.evenements.empty(), "ni lien de vie ni événement");
}

static void contactMortelNote() {
    Etat etat = etatDeDepart();
    int source = ajouterCreature(etat, 0, 1, 1, {mot_cle_contact_mortel});
    int cible = ajouterCreature(etat, 1, 5, 5, {});
    Journal journal;
    verifier(infliger(etat, source, false, cible, 1, journal).etat().objets[cible].blesseParContactMortel, "blessé par contact mortel");
    int sansContact = ajouterCreature(etat, 0, 1, 1, {});
    verifier(!infliger(etat, sansContact, false, cible, 1, journal).etat().objets[cible].blesseParContactMortel, "sans contact mortel : non");
}

static void lienDeVie() {
    Etat etat = etatDeDepart();
    int source = ajouterCreature(etat, 0, 2, 2, {mot_cle_lien_de_vie});
    int cible = ajouterCreature(etat, 1, 1, 5, {});
    Journal journal;
    Relecture surJoueur = infliger(etat, source, true, 1, 2, journal);
    verifier(surJoueur.etat().joueurs[1].vie == 18 && surJoueur.etat().joueurs[0].vie == 22, "lien de vie sur joueur");
    const Evenement& gain = journal.evenements.back();
    verifier(gain.code == evenement_lien_de_vie && gain.cause == journal.evenements.size() - 2 && gain.b == 0 && gain.c == 2,
             "gain causé par les dégâts");
    verifier(infliger(etat, source, false, cible, 2, journal).etat().joueurs[0].vie == 22, "lien de vie sur créature");
}

int main() {
    joueurPerdDesPointsDeVie();
    creatureMarqueeDesDegats();
    zeroDegatNInfligeRien();
    contactMortelNote();
    lienDeVie();
    return 0;
}
