#include "cartes/Lecture.hpp"

#include "cartes/Cout.hpp"
#include "cartes/LectureCibles.hpp"
#include "cartes/Traduction.hpp"
#include "codes/Couleurs.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"

Effet unEffet(int genre, int quantite, int sujet) {
    Effet effet;
    effet.genre = genre;
    effet.quantite = quantite;
    effet.sujet = sujet;
    return effet;
}

// entre début et fin, vide si le texte n'a pas cette forme
static std::string milieu(const std::string& texte, const std::string& debut, const std::string& fin) {
    if (!commencePar(texte, debut) || !finitPar(texte, fin) || texte.size() <= debut.size() + fin.size()) {
        return "";
    }
    return texte.substr(debut.size(), texte.size() - debut.size() - fin.size());
}

static bool ajouter(Lecture& lecture, const Effet& effet) {
    lecture.effets.push_back(effet);
    return true;
}

// « artifact card » → choisir au plus un, parmi les cartes de la zone ou celles regardées
static bool lireChoix(const std::string& groupe, int minimum, const Critere& ou, Lecture& lecture) {
    ExigenceDeCible filtre;
    if (!lireGroupe(groupe, filtre)) {
        return false;
    }
    filtre.criteres.push_back(ou);
    if (ou.genre == critere_vu) {
        filtre.criteres.push_back({critere_zone, zone_bibliotheque});
    }
    Effet choisir = unEffet(effet_choisir, 1);
    choisir.valeur = minimum;
    choisir.filtre = {filtre};
    return ajouter(lecture, choisir);
}

static std::string sansArticle(const std::string& texte) {
    for (const std::string& article : {"a ", "an "}) {
        if (commencePar(texte, article)) {
            return texte.substr(std::string(article).size());
        }
    }
    return texte;
}

// « search your library for a basic land card, put it onto the battlefield tapped, then shuffle »
bool lireRecherche(const std::string& phrase, Lecture& lecture) {
    const bool facultatif = commencePar(phrase, "you may ");
    const std::string texte = facultatif ? phrase.substr(8) : phrase;
    const std::string debut = "search your library for ";
    int virgule = texte.find(", ");
    if (!commencePar(texte, debut) || !finitPar(texte, ", then shuffle") || virgule < 0) {
        return false;
    }
    const std::string quoi = sansArticle(texte.substr(debut.size(), virgule - debut.size()));
    if (!lireChoix(quoi, quoi == "card" ? 1 : 0, {critere_zone, zone_bibliotheque}, lecture)) {
        return false;
    }
    Effet& choisir = lecture.effets.back();
    choisir.filtre[0].controleur = controle_toi;
    choisir.facultatif = facultatif;
    Effet ranger = unEffet(texte.find("onto the battlefield") != std::string::npos ? effet_mettre_en_jeu : effet_vers_la_main, 0, sujet_retenus);
    ranger.force = texte.find("onto the battlefield tapped") != std::string::npos ? 1 : 0;
    ranger.siFait = facultatif;
    Effet melanger = unEffet(effet_melanger);
    melanger.siFait = facultatif;
    ajouter(lecture, ranger);
    return ajouter(lecture, melanger);
}

static bool lireCartesRegardees(const std::string& texte, Lecture& lecture) {
    const std::string nombre = milieu(texte, "look at the top ", " cards of your library");
    if (!nombre.empty() && lireNombre(nombre) > 0) {
        Effet retenir = unEffet(effet_retenir_dessus, lireNombre(nombre));
        retenir.valeur = role_vue;
        return ajouter(lecture, retenir);
    }
    const std::string choisie = milieu(texte, "reveal ", " from among them and put it into your hand");
    if (!choisie.empty()) {
        return lireChoix(sansArticle(choisie), 0, {critere_vu, 0}, lecture) && ajouter(lecture, unEffet(effet_vers_la_main, 0, sujet_retenus));
    }
    return false;
}

// cartes du cimetière visées ou choisies
static bool lireCimetiere(const std::string& texte, Lecture& lecture) {
    struct Destination {
        std::string debut;
        std::string fin;
        int genre;
        int engagee;
        int controleur;         // Effet::endurance de effet_mettre_en_jeu
    };
    static const std::vector<Destination> destinations = {
        {"return ", " to your hand", effet_vers_la_main, 0, 0},
        {"return ", " to the battlefield", effet_mettre_en_jeu, 0, 0},
        {"put ", " onto the battlefield tapped under your control", effet_mettre_en_jeu, 1, 1},
        {"put ", " on top of your library", effet_sur_la_bibliotheque, 0, 0},
        {"shuffle ", " into your library", effet_dans_la_bibliotheque, 0, 0},
    };
    for (const Destination& destination : destinations) {
        const std::string quoi = milieu(texte, destination.debut, destination.fin);
        if (quoi.empty()) {
            continue;
        }
        Effet effet = unEffet(destination.genre);
        effet.force = destination.engagee;
        effet.endurance = destination.controleur;
        if (quoi == "this card from your graveyard") {
            effet.sujet = sujet_source;
            return ajouter(lecture, effet);
        }
        if (quoi.find(" graveyard") == std::string::npos) {
            return false;
        }
        if (commencePar(quoi, "a ") || commencePar(quoi, "an ")) {
            if (!lireChoix(sansArticle(quoi), 1, {critere_zone, zone_cimetiere}, lecture)) {
                return false;
            }
            effet.sujet = sujet_retenus;
            return ajouter(lecture, effet);
        }
        return lireSujet(quoi, lecture, effet) && ajouter(lecture, effet);
    }
    return false;
}

static bool lirePile(const std::string& texte, Lecture& lecture) {
    if (commencePar(texte, "counter ")) {
        const std::string paiement = " unless its controller pays ";
        const int saufSi = texte.find(paiement);
        Effet payer = unEffet(effet_payer_mana, 0, sujet_controleur_de_la_cible);
        if (saufSi > 0) {
            payer.quantite = lireCout(texte.substr(saufSi + paiement.size())).generique;
            payer.decideur = sujet_controleur_de_la_cible;
            payer.facultatif = true;
            ajouter(lecture, payer);
        }
        const int avant = lecture.effets.size();
        if (!lireAction(texte.substr(0, saufSi > 0 ? saufSi : texte.size()), "counter ", effet_contrer, lecture)) {
            return false;
        }
        lecture.effets[avant].sinon = saufSi > 0;
        return true;
    }
    if (commencePar(texte, "choose new targets for target ")) {
        return lireAction(texte, "choose new targets for ", effet_changer_les_cibles, lecture);
    }
    if (texte == "choose new targets for the copy") {
        return ajouter(lecture, unEffet(effet_changer_les_cibles, 0, sujet_retenus));
    }
    return lireAction(texte, "copy ", effet_copier_le_sort, lecture);
}

static bool lireControle(const std::string& texte, Lecture& lecture) {
    if (commencePar(texte, "gain control of ")) {
        const std::string fin = " until end of turn";
        const bool passager = finitPar(texte, fin);
        if (!lireAction(passager ? texte.substr(0, texte.size() - fin.size()) : texte, "gain control of ", effet_prendre_controle, lecture)) {
            return false;
        }
        lecture.effets.back().duree = passager ? duree_fin_du_tour : duree_permanente;
        return true;
    }
    if (commencePar(texte, "exchange control of ")) {
        const std::vector<std::string> sujets = decouper(texte.substr(20), " and ");
        Effet echanger = unEffet(effet_echanger_controle);
        Effet autre;
        if (sujets.size() != 2 || !lireSujet(sujets[0], lecture, echanger) || !lireSujet(sujets[1], lecture, autre)) {
            return false;
        }
        echanger.valeur = autre.cible;
        return ajouter(lecture, echanger);
    }
    return false;
}

// « then that creature fights target creature … », « it deals damage equal to its power to target creature … »
static bool lireDuel(const std::string& texte, Lecture& lecture) {
    const std::string combat = "that creature fights ";
    const std::string frappe = "this deals damage equal to its power to ";
    if (lecture.cibles.size() != 1 || (!commencePar(texte, combat) && !commencePar(texte, frappe))) {
        return false;
    }
    Effet duel = unEffet(commencePar(texte, combat) ? effet_combattre : effet_frapper);
    if (!lireSujet(texte.substr(commencePar(texte, combat) ? combat.size() : frappe.size()), lecture, duel)) {
        return false;
    }
    duel.valeur = 0;        // rang de la créature qui se bat ou frappe
    return ajouter(lecture, duel);
}

static bool lireCopie(const std::string& texte, Lecture& lecture) {
    const std::string debut = "create a token that's a copy of ";
    const std::string artefact = ", except it's an artifact in addition to its other types";
    if (!commencePar(texte, debut)) {
        return false;
    }
    const bool artefactEnPlus = finitPar(texte, artefact);
    if (!lireAction(artefactEnPlus ? texte.substr(0, texte.size() - artefact.size()) : texte, debut, effet_creer_copie, lecture)) {
        return false;
    }
    lecture.effets.back().force = artefactEnPlus ? 1 : 0;
    return true;
}

static bool lireRepartition(const std::string& texte, Lecture& lecture) {
    Effet effet;
    ExigenceDeCible cible;
    if (texte == "this deals 2 damage divided as you choose among one or two targets") {
        effet = unEffet(effet_repartir_degats, 2);
        lireCible("any target", cible);
        cible.maximum = 2;
    } else if (texte == "distribute four +1/+1 counters among any number of target creatures you control") {
        effet = unEffet(effet_repartir_compteurs, 4);
        lireCible("any number of target creatures you control", cible);
        cible.maximum = 4;
    } else if (texte == "this deals 2 damage to each of two targets") {
        effet = unEffet(effet_infliger_degats, 2, sujet_chaque_cible);
        lireCible("any target", cible);
        cible.minimum = 2;
        cible.maximum = 2;
    } else {
        return false;
    }
    effet.cible = lecture.cibles.size();
    lecture.cibles.push_back(cible);
    return ajouter(lecture, effet);
}

bool lireActionSurCartes(const std::string& texte, Lecture& lecture) {
    const std::string vises = milieu(texte, "choose ", "");
    if (commencePar(vises, "target ")) {
        Effet sansEffet;
        return lireSujet(vises, lecture, sansEffet);
    }
    const std::string meules = milieu(texte, "target player mills ", " cards");
    if (!meules.empty()) {
        Effet meuler = unEffet(effet_meuler, lireNombre(meules));
        return meuler.quantite > 0 && lireSujet("target player", lecture, meuler) && ajouter(lecture, meuler);
    }
    const std::string meulees = milieu(texte, "mill ", " cards");
    if (!meulees.empty()) {
        return lireNombre(meulees) > 0 && ajouter(lecture, unEffet(effet_meuler, lireNombre(meulees)));
    }
    const std::string exilee = milieu(texte, "exile ", " until this leaves the battlefield");
    if (!exilee.empty()) {
        return lireAction("exile " + exilee, "exile ", effet_exiler_jusqu_au_depart, lecture);
    }
    const std::string animes = milieu(texte, "", " become artifact creatures until end of turn");
    if (!animes.empty()) {
        Effet animer = unEffet(effet_devenir_creature);
        return lireSujet(animes, lecture, animer) && ajouter(lecture, animer);
    }
    // « return another permanent you control » : choisi à la résolution, pas ciblé
    const std::string renvoye = milieu(texte, "return another ", " to its owner's hand");
    if (!renvoye.empty() && !commencePar(renvoye, "target ")) {
        if (!lireChoix(renvoye, 1, {critere_zone, zone_champ_de_bataille}, lecture)) {
            return false;
        }
        lecture.effets.back().filtre[0].autreQueLaSource = true;
        return ajouter(lecture, unEffet(effet_renvoyer_en_main, 0, sujet_retenus));
    }
    const std::string mana = milieu(texte, "pay {", "}");
    if (estUnNombre(mana)) {
        return ajouter(lecture, unEffet(effet_payer_mana, std::stoi(mana)));
    }
    return lireCartesRegardees(texte, lecture) || lireCimetiere(texte, lecture) || lirePile(texte, lecture) || lireControle(texte, lecture)
        || lireDuel(texte, lecture) || lireCopie(texte, lecture) || lireRepartition(texte, lecture);
}

// phrases toutes faites, sans rien de variable
bool lirePhraseFixe(const std::string& texte, Lecture& lecture) {
    if (texte == "put the rest on the bottom of your library in any order" || texte == "put the rest on the bottom of your library in a random order") {
        return ajouter(lecture, unEffet(finitPar(texte, "random order") ? effet_au_fond_au_hasard : effet_au_fond, 0, sujet_non_retenus));
    }
    if (texte == "cast a spell from among them without paying its mana cost") {
        ajouter(lecture, unEffet(effet_reperer_lancables));
        lireChoix("card", 0, {critere_vu, 0}, lecture);
        lecture.effets.back().filtre[0].criteres.push_back({critere_lancable, 0});
        Effet lancer = unEffet(effet_lancer, 0, sujet_retenus);
        lancer.valeur = 1;
        return ajouter(lecture, lancer);
    }
    if (texte == "exile the top card of your library" || texte == "exile the top card of your library face down") {
        Effet retenir = unEffet(effet_retenir_dessus, 1);
        retenir.valeur = role_choisie;
        ajouter(lecture, retenir);
        Effet exiler = unEffet(effet_exiler_carte, 0, sujet_retenus);
        exiler.valeur = finitPar(texte, "face down") ? 1 : 0;       // liée à la source
        return ajouter(lecture, exiler);
    }
    if (texte == "put all cards exiled with this into their owners' hands") {
        return ajouter(lecture, unEffet(effet_vers_la_main, 0, sujet_exiles_par_la_source));
    }
    if (texte == "cast that card") {
        Effet lancer = unEffet(effet_lancer, 0, sujet_retenus);
        lancer.valeur = 0;
        return ajouter(lecture, lancer);
    }
    if (texte == "play that card until end of turn") {
        Effet jouer = unEffet(effet_permettre_de_jouer, 0, sujet_retenus);
        jouer.valeur = 0;
        return ajouter(lecture, jouer);
    }
    if (texte == "discard all the cards in your hand") {
        return ajouter(lecture, unEffet(effet_defausser_la_main));
    }
    if (texte == "draw that many cards") {
        Effet piocher = unEffet(effet_piocher);
        piocher.quantiteDe = quantite_nombre_retenu;
        return ajouter(lecture, piocher);
    }
    if (texte == "get that many {e}") {
        Effet gagner = unEffet(effet_gagner_energie);
        gagner.quantiteDe = quantite_cause;
        return ajouter(lecture, gagner);
    }
    if (texte == "this deals that much damage to that creature" && !lecture.cibles.empty()) {
        Effet infliger = unEffet(effet_infliger_degats, 0, sujet_cible);
        infliger.quantiteDe = quantite_nombre_retenu;
        return ajouter(lecture, infliger);
    }
    if (texte == "draw an additional card") {
        return ajouter(lecture, unEffet(effet_piocher, 1));
    }
    if (texte == "remove two hour counters from this") {
        return ajouter(lecture, unEffet(effet_retirer_marqueurs, 2, sujet_source));
    }
    if (texte == "pay any amount of {e}") {
        return ajouter(lecture, unEffet(effet_energie_au_choix, 1));
    }
    if (commencePar(texte, "sacrifice this unless you pay {e}")) {
        Effet payer = unEffet(effet_perdre_energie, decouper(texte, "{e}").size() - 1);
        payer.facultatif = true;
        ajouter(lecture, payer);
        Effet sacrifier = unEffet(effet_sacrifier, 0, sujet_source);
        sacrifier.sinon = true;
        return ajouter(lecture, sacrifier);
    }
    if (texte == "add {r}{r}") {
        Effet ajout = unEffet(effet_ajouter_mana, 2);
        ajout.valeur = couleur_rouge;
        return ajouter(lecture, ajout);
    }
    if (texte == "prevent all damage that would be dealt to you this turn by a source of your choice") {
        lireChoix("permanent", 1, {critere_zone, zone_champ_de_bataille}, lecture);
        lecture.effets.back().filtre[0].criteres.push_back({critere_zone, zone_pile});
        Effet prevenir = unEffet(effet_prevenir_source, 0, sujet_retenus);
        return ajouter(lecture, prevenir);
    }
    if (texte == "it becomes an artifact creature until end of turn") {
        return ajouter(lecture, unEffet(effet_devenir_creature, 0, sujet_source));
    }
    if (commencePar(texte, "tap or untap ")) {
        return lireAction(texte, "tap or untap ", effet_engager_ou_degager, lecture);
    }
    if (texte == "attach this to it") {
        return ajouter(lecture, unEffet(effet_attacher, 0, sujet_cause));
    }
    if (texte == "each player may scry 1") {
        return ajouter(lecture, unEffet(effet_regard, 1)) && ajouter(lecture, unEffet(effet_regard, 1, sujet_adversaires));
    }
    if (texte == "exile this") {
        return ajouter(lecture, unEffet(effet_exiler_apres_resolution, 0, sujet_source));
    }
    return false;
}
