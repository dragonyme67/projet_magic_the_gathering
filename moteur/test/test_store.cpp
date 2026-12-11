#include "ReglesREGLES.hh"
#include "codes/Evenements.hpp"
#include "journal/Journal.hpp"
#include "partie/Hasard.hpp"
#include "store/Relecture.hpp"
#include "test/Test.hpp"

static void storeSeCree() {
    Journal journal;
    Hasard hasard(7);
    Relecture relecture(etatDeDepart());
    chr::Shared_obj<REGLES> store = REGLES::create(journal, hasard, relecture);
    verifier(journal.evenements.empty(), "store neuf n'écrit rien");
}

static void storeEcritDansJournalDePartie() {
    Journal journal;
    Hasard hasard(7);
    Relecture relecture(etatDeDepart());
    chr::Shared_obj<REGLES> store = REGLES::create(journal, hasard, relecture);
    store->journal.ajouter(evenement_refus, -1);
    verifier(journal.evenements.size() == 1, "store écrit dans journal de partie");
}

static void storeTireAvecHasardDePartie() {
    Journal journal;
    Hasard hasard(7);
    Hasard reference(7);
    reference.tirer(1000);
    Relecture relecture(etatDeDepart());
    chr::Shared_obj<REGLES> store = REGLES::create(journal, hasard, relecture);
    store->hasard.tirer(1000);
    verifier(hasard.tirer(1000) == reference.tirer(1000), "store tire avec hasard de partie");
}

static void sansRefusRienARelire() {
    Relecture relecture = projeterPuisRelire(etatDeDepart());
    verifier(!relecture.aRefuse() && relecture.codeDuRefus() == refus_aucun, "sans refus : accepté");
}

static void premierRefusGarde() {
    Journal journal;
    Hasard hasard(7);
    Relecture relecture(etatDeDepart());
    chr::Shared_obj<REGLES> store = REGLES::create(journal, hasard, relecture);
    store->refus(7, 70);
    store->refus(9, 90);
    store->refus(11, 110);
    store->relire();
    verifier(relecture.aRefuse(), "refus relu");
    verifier(relecture.codeDuRefus() == 7 && relecture.valeurDuRefus() == 70, "premier refus gardé");
}

int main() {
    storeSeCree();
    storeEcritDansJournalDePartie();
    storeTireAvecHasardDePartie();
    sansRefusRienARelire();
    premierRefusGarde();
    return 0;
}
