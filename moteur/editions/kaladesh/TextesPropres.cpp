#include "editions/kaladesh/TextesPropres.hpp"

#include "cartes/LectureCibles.hpp"
#include "cartes/Traduction.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Types.hpp"
#include "codes/Zones.hpp"

static Effet avecValeur(Effet effet, int valeur) {
    effet.valeur = valeur;
    return effet;
}

static Effet selon(Effet effet, int quantite) {
    effet.quantiteDe = quantite;
    return effet;
}

static Effet facultatif(Effet effet) {
    effet.facultatif = true;
    return effet;
}

static Effet sinon(Effet effet) {
    effet.sinon = true;
    return effet;
}


static ExigenceDeCible filtre(const std::vector<int>& types, const std::vector<Critere>& criteres, int controleur = controle_tous) {
    ExigenceDeCible filtre;
    filtre.types = types;
    filtre.criteres = criteres;
    filtre.controleur = controleur;
    return filtre;
}

static Effet choisir(int minimum, int maximum, const ExigenceDeCible& parmi, int qui = sujet_controleur) {
    Effet effet = unEffet(effet_choisir, maximum, qui);
    effet.valeur = minimum;
    effet.filtre = {parmi};
    return effet;
}

static ExigenceDeCible cible(const std::string& groupe) {
    ExigenceDeCible exigence;
    lireCible(groupe, exigence);
    return exigence;
}

static const Critere parmiLesVues = {critere_vu, 0};
static const Critere enBibliotheque = {critere_zone, zone_bibliotheque};
static const Critere enExil = {critere_zone, zone_exil};

// --- 9 Cataclysmic Gearhulk
static Lecture cataclysmicGearhulk() {
    Lecture lecture;
    const Critere pasUnTerrain = {critere_type_interdit, type_terrain};
    for (int joueur : {sujet_joueur_actif, sujet_autre_joueur}) {
        for (int type : {type_artefact, type_creature, type_enchantement, type_planeswalker}) {
            lecture.effets.push_back(choisir(1, 1, filtre({type}, {pasUnTerrain}, controle_toi), joueur));
        }
    }
    Effet sacrifier = unEffet(effet_sacrifier, 0, sujet_groupe);
    sacrifier.filtre = {filtre({}, {pasUnTerrain, {critere_pas_choisi, 0}})};
    lecture.effets.push_back(sacrifier);
    return lecture;
}

// --- 67 Torrential Gearhulk
static Lecture torrentialGearhulk() {
    Lecture lecture;
    lecture.cibles = {cible("target instant card from your graveyard")};
    Effet lancer = avecValeur(facultatif(unEffet(effet_lancer, 0, sujet_cible)), 1);
    lancer.force = 1;       // exilée ensuite
    lecture.effets = {lancer};
    return lecture;
}

// --- 71 Aetherborn Marauder : un marqueur par réponse (regles/82)
static Lecture aetherbornMarauder() {
    Lecture lecture;
    ExigenceDeCible autresPermanents = filtre({}, {{critere_avec_marqueur, 0}}, controle_toi);
    autresPermanents.autreQueLaSource = true;
    lecture.effets = {choisir(0, 1, autresPermanents), unEffet(effet_propre, 0, sujet_retenus),
                      selon(unEffet(effet_compteurs, 0, sujet_source), quantite_nombre_retenu)};
    return lecture;
}

// --- 84 Gonti, Lord of Luxury
static Lecture gonti() {
    Lecture lecture;
    lecture.cibles = {cible("target opponent")};
    Effet jouer = avecValeur(unEffet(effet_permettre_de_jouer, 0, sujet_retenus), 1);       // avec tout mana
    jouer.duree = duree_permanente;
    lecture.effets = {avecValeur(unEffet(effet_retenir_dessus, 4, sujet_cible), role_vue), choisir(1, 1, filtre({}, {parmiLesVues, enBibliotheque})),
                      unEffet(effet_exiler_carte, 0, sujet_retenus), jouer, unEffet(effet_au_fond_au_hasard, 0, sujet_non_retenus)};
    return lecture;
}

// --- 85 Harsh Scrutiny
static Lecture harshScrutiny() {
    Lecture lecture;
    lecture.cibles = {cible("target opponent")};
    lecture.effets = {choisir(1, 1, filtre({type_creature}, {{critere_zone, zone_main}}, controle_adversaire)),
                      unEffet(effet_defausser_carte, 0, sujet_retenus), unEffet(effet_regard, 1)};
    return lecture;
}

// --- 88 Lost Legacy (regles/82)
static Lecture lostLegacy() {
    Lecture lecture;
    lecture.cibles = {cible("target player")};
    lecture.effets = {avecValeur(unEffet(effet_propre), 0), avecValeur(unEffet(effet_propre), 1), unEffet(effet_melanger, 0, sujet_cible),
                      selon(unEffet(effet_piocher, 0, sujet_cible), quantite_nombre_retenu)};
    return lecture;
}

// --- 112 Combustible Gearhulk
static Lecture combustibleGearhulk() {
    Lecture lecture;
    lecture.cibles = {cible("target opponent")};
    Effet piocher = facultatif(unEffet(effet_piocher, 3));
    piocher.decideur = sujet_cible;
    lecture.effets = {piocher, sinon(unEffet(effet_meuler, 3)), sinon(selon(unEffet(effet_infliger_degats, 0, sujet_cible), quantite_valeur_meulees))};
    return lecture;
}

// --- 122 Madcap Experiment (regles/83)
static Lecture madcapExperiment() {
    Lecture lecture;
    lecture.effets = {unEffet(effet_propre), unEffet(effet_mettre_en_jeu, 0, sujet_retenus), unEffet(effet_au_fond_au_hasard, 0, sujet_non_retenus),
                      selon(unEffet(effet_infliger_degats), quantite_nombre_retenu)};
    return lecture;
}

// --- 152 Dubious Challenge : les cartes exilées redeviennent « regardées » pour le choix de l'adversaire
static Lecture dubiousChallenge() {
    Lecture lecture;
    lecture.cibles = {cible("target opponent")};
    Effet chezLui = unEffet(effet_mettre_en_jeu, 0, sujet_retenus);
    chezLui.endurance = 2;
    Effet chezToi = unEffet(effet_mettre_en_jeu, 0, sujet_non_retenus);
    chezToi.endurance = 1;
    lecture.effets = {avecValeur(unEffet(effet_retenir_dessus, 10), role_vue), choisir(0, 2, filtre({type_creature}, {parmiLesVues, enBibliotheque})),
                      unEffet(effet_exiler_carte, 0, sujet_retenus), unEffet(effet_melanger), unEffet(effet_oublier_le_choix),
                      choisir(0, 1, filtre({}, {parmiLesVues, enExil}), sujet_cible), chezLui, chezToi};
    return lecture;
}

// --- 163 Nissa, Vital Force, +1
static Lecture nissaAnimeUnTerrain() {
    Lecture lecture;
    lecture.cibles = {cible("target land you control")};
    Effet animer = avecValeur(unEffet(effet_devenir_creature, 0, sujet_cible), type_elemental);
    Effet bonus = unEffet(effet_bonus, 0, sujet_cible);
    bonus.force = 5;
    bonus.endurance = 5;
    Effet celerite = avecValeur(unEffet(effet_donner_mot_cle, 0, sujet_cible), mot_cle_celerite);
    animer.duree = bonus.duree = celerite.duree = duree_jusqu_a_ton_tour;
    lecture.effets = {unEffet(effet_degager, 0, sujet_cible), animer, bonus, celerite};
    return lecture;
}

// --- 178 Depala, Pilot Exemplar
static Lecture depala() {
    Lecture lecture;
    lecture.effets = {facultatif(unEffet(effet_mana_au_choix, 1)), selon(avecValeur(unEffet(effet_retenir_dessus), role_vue), quantite_nombre_retenu),
                      choisir(nombre_libre, nombre_libre, filtre({type_nain, type_vehicule}, {parmiLesVues, enBibliotheque})),
                      unEffet(effet_vers_la_main, 0, sujet_retenus), unEffet(effet_au_fond_au_hasard, 0, sujet_non_retenus)};
    return lecture;
}

// --- 179 Dovin Baan, +1
static Lecture dovinAffaiblit() {
    Lecture lecture;
    lecture.cibles = {cible("up to one target creature")};
    Effet malus = unEffet(effet_bonus, 0, sujet_cible);
    malus.force = -3;
    Effet bloquer = avecValeur(unEffet(effet_donner_mot_cle, 0, sujet_cible), mot_cle_capacites_bloquees);
    malus.duree = bloquer.duree = duree_jusqu_a_ton_tour;
    lecture.effets = {malus, bloquer};
    return lecture;
}

// --- 184 Rashmi, Eternities Crafter
static Lecture rashmi() {
    Lecture lecture;
    Effet lancer = avecValeur(facultatif(unEffet(effet_lancer, 0, sujet_retenus)), 1);
    lancer.condition = condition_valeur_moindre;
    lecture.effets = {avecValeur(unEffet(effet_retenir_dessus, 1), role_choisie), lancer, sinon(unEffet(effet_vers_la_main, 0, sujet_retenus))};
    return lecture;
}

// --- 186 Saheeli Rai, -2 et -7
static Lecture saheeliCopie() {
    Lecture lecture;
    lecture.cibles = {cible("target artifact or creature you control")};
    Effet copier = unEffet(effet_creer_copie, 0, sujet_cible);
    copier.force = 1;           // artefact en plus
    copier.endurance = 1;       // célérité, exilée à la prochaine étape de fin
    lecture.effets = {copier};
    return lecture;
}

static Lecture saheeliCherche() {
    Lecture lecture;
    lecture.effets = {choisir(0, 3, filtre({type_artefact}, {enBibliotheque, {critere_noms_differents, 0}}, controle_toi)),
                      unEffet(effet_mettre_en_jeu, 0, sujet_retenus), unEffet(effet_melanger)};
    return lecture;
}

// --- 194 Animation Module, seconde capacité (regles/86)
static Lecture animationModule() {
    Lecture lecture;
    ExigenceDeCible permanentOuJoueur;
    permanentOuJoueur.joueur = true;
    lecture.cibles = {permanentOuJoueur};
    lecture.effets = {unEffet(effet_propre, 0, sujet_cible)};
    return lecture;
}

// --- 8 Captured by the Consulate (regles/80)
static Lecture capturedByTheConsulate() {
    Lecture lecture;
    lecture.effets = {unEffet(effet_propre, 0, sujet_cause)};
    return lecture;
}

// --- 183 Kambal, 216 Ghirapur Orrery : « that player »
static Lecture kambal() {
    Lecture lecture;
    lecture.effets = {unEffet(effet_perdre_vie, 2, sujet_adversaires), unEffet(effet_gagner_vie, 2)};
    return lecture;
}

static Lecture ghirapurOrrery() {
    Lecture lecture;
    lecture.effets = {unEffet(effet_piocher, 3, sujet_joueur_actif)};
    return lecture;
}

struct TextePropre {
    const char* texte;
    Lecture (*lire)();
};

static const TextePropre textes[] = {
    {"if it has a single target, change the target to enchanted creature if able", capturedByTheConsulate},
    {"each player chooses an artifact, a creature, an enchantment, and a planeswalker from among the nonland permanents they control, then sacrifices the rest",
     cataclysmicGearhulk},
    {"you may cast target instant card from your graveyard without paying its mana cost. if that spell would be put into your graveyard, exile it instead",
     torrentialGearhulk},
    {"move any number of +1/+1 counters from other permanents you control onto this", aetherbornMarauder},
    {"look at the top four cards of target opponent's library, exile one of them face down, then put the rest on the bottom of that library in a random order. you "
     "may cast that card for as long as it remains exiled, and mana of any type can be spent to cast that spell",
     gonti},
    {"target opponent reveals their hand. you choose a creature card from it. that player discards that card. scry 1", harshScrutiny},
    {"choose a nonartifact, nonland card name. search target player's graveyard, hand, and library for any number of cards with that name and exile them. that "
     "player shuffles, then draws a card for each card exiled from their hand this way",
     lostLegacy},
    {"target opponent may have you draw three cards. if the player doesn't, you mill three cards, then this deals damage to that player equal to the total mana value "
     "of those cards",
     combustibleGearhulk},
    {"reveal cards from the top of your library until you reveal an artifact card. put that card onto the battlefield and the rest on the bottom of your library in a "
     "random order. this deals damage to you equal to the number of cards revealed this way",
     madcapExperiment},
    {"look at the top ten cards of your library, exile up to two creature cards from among them, then shuffle. target opponent may choose one of the exiled cards and "
     "put it onto the battlefield under their control. put the rest onto the battlefield under your control",
     dubiousChallenge},
    {"untap target land you control. until your next turn, it becomes a 5/5 elemental creature with haste. it's still a land", nissaAnimeUnTerrain},
    {"you may pay {x}. if you do, reveal the top x cards of your library, put all dwarf and vehicle cards from among them into your hand, then put the rest on the "
     "bottom of your library in a random order",
     depala},
    {"until your next turn, up to one target creature gets -3/-0 and its activated abilities can't be activated", dovinAffaiblit},
    {"reveal the top card of your library. you may cast it without paying its mana cost if it's a spell with lesser mana value. if you don't cast it, put it into "
     "your hand",
     rashmi},
    {"create a token that's a copy of target artifact or creature you control, except it's an artifact in addition to its other types. that token gains haste. exile "
     "it at the beginning of the next end step",
     saheeliCopie},
    {"search your library for up to three artifact cards with different names, put them onto the battlefield, then shuffle", saheeliCherche},
    {"choose a counter on target permanent or player. give that permanent or player another counter of that kind", animationModule},
    {"that player loses 2 life and you gain 2 life", kambal},
    {"that player draws three cards", ghirapurOrrery},
};

bool lireTextePropre(const std::string& texte, Lecture& lecture) {
    for (const TextePropre& propre : textes) {
        if (texte == propre.texte) {
            lecture = propre.lire();
            return true;
        }
    }
    return false;
}
