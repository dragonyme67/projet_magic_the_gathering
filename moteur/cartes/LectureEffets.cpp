#include "cartes/LectureEffets.hpp"

#include "cartes/Lecture.hpp"
#include "cartes/LectureCibles.hpp"
#include "cartes/Traduction.hpp"
#include "codes/MotsCles.hpp"
#include "codes/Types.hpp"
#include "editions/kaladesh/TextesPropres.hpp"

std::string remplacer(std::string texte, const std::string& ancien, const std::string& nouveau) {
    if (ancien.empty()) {
        return texte;
    }
    int position = texte.find(ancien);
    while (position >= 0) {
        texte.replace(position, ancien.size(), nouveau);
        position = texte.find(ancien, position + nouveau.size());
    }
    return texte;
}

std::string normaliser(const std::string& texte, const std::string& nom) {
    std::string resultat = remplacer(minuscules(sansRappel(texte)), minuscules(nom), "this");
    int virgule = nom.find(", ");
    if (virgule > 0) resultat = remplacer(resultat, minuscules(nom.substr(0, virgule)), "this");
    const std::vector<std::string> designations = {"this creature", "this artifact", "this enchantment", "this vehicle", "this land", "this aura",
                                                  "this equipment"};
    resultat = remplacer(resultat, " ,", ",");       // rappel retiré avant une virgule
    for (const std::string& designation : designations) {
        resultat = remplacer(resultat, designation, "this");
    }
    return remplacer(resultat, "\xe2\x88\x92", "-");     // signe moins typographique
}

bool lireSujet(const std::string& texte, Lecture& lecture, Effet& effet) {
    if (texte == "this") {
        effet.sujet = sujet_source;
    } else if (texte == "it" || ((texte == "that creature" || texte == "the creature") && !lecture.cibles.empty())) {
        effet.sujet = lecture.cibles.empty() ? sujet_source : sujet_cible;
        effet.cible = lecture.cibles.size() - 1;
    } else if (texte == "that creature" || texte == "that vehicle") {
        effet.sujet = sujet_cause;
    } else if (texte == "enchanted permanent" || texte == "enchanted creature") {
        effet.sujet = sujet_porteur;
    } else if (texte == "that creature's controller") {
        if (lecture.cibles.empty()) {
            return false;
        }
        effet.sujet = sujet_controleur_de_la_cible;
        effet.cible = lecture.cibles.size() - 1;
    } else if (texte == "that card") {
        // carte ciblée juste avant, suivie dans sa nouvelle zone (« exile target creature, then return that card »)
        if (lecture.cibles.empty()) {
            return false;
        }
        effet.sujet = sujet_cible;
        effet.cible = lecture.cibles.size() - 1;
    } else if (texte == "you") {
        effet.sujet = sujet_controleur;
    } else if (texte == "each opponent") {
        effet.sujet = sujet_adversaires;
    } else if (texte == "each creature") {
        effet.sujet = sujet_chaque_creature;
    } else if (texte == "creatures you control") {
        effet.sujet = sujet_tes_creatures;
    } else if (texte == "creatures your opponents control") {
        effet.sujet = sujet_creatures_adverses;
    } else {
        ExigenceDeCible exigence;
        if (lireCible(texte, exigence)) {
            lecture.cibles.push_back(exigence);
            effet.sujet = exigence.maximum == 1 ? sujet_cible : sujet_chaque_cible;
            effet.cible = lecture.cibles.size() - 1;
            return true;
        }
        std::string groupe = texte;
        for (const std::string& debut : {"all ", "each "}) {
            if (commencePar(groupe, debut)) {
                groupe = groupe.substr(debut.size());
            }
        }
        ExigenceDeCible filtre;
        const bool unSeul = commencePar(texte, "a ") || commencePar(texte, "an ") || commencePar(texte, "another ") || texte.find("target") != std::string::npos;
        if (unSeul || !lireGroupe(groupe, filtre)) {
            return false;
        }
        effet.sujet = sujet_groupe;
        effet.filtre = {filtre};
    }
    return true;
}

// « +2/+2 », « -1/-0 »
bool lireBonus(const std::string& texte, Effet& effet) {
    std::vector<std::string> parts = decouper(texte, "/");
    if (parts.size() != 2 || parts[0].size() < 2 || parts[1].size() < 2) {
        return false;
    }
    int valeurs[2] = {0, 0};
    for (int i = 0; i < 2; i++) {
        int nombre = lireNombre(parts[i].substr(1));
        if ((parts[i][0] != '+' && parts[i][0] != '-') || nombre < 0) {
            return false;
        }
        valeurs[i] = parts[i][0] == '-' ? -nombre : nombre;
    }
    effet.force = valeurs[0];
    effet.endurance = valeurs[1];
    return true;
}

// « vigilance and trample », « flying »
static bool lireMotsClesDonnes(const std::string& texte, Effet modele, Lecture& lecture) {
    for (const std::string& nom : decouper(remplacer(texte, ", and ", " and "), " and ")) {
        Effet effet = modele;
        effet.genre = effet_donner_mot_cle;
        if (!codeDuMotCle(nom, effet.valeur)) {
            return false;
        }
        lecture.effets.push_back(effet);
    }
    return true;
}

// « +x/+x » : multiplié par la quantité calculée
static bool lireBonusX(const std::string& texte, Effet& effet) {
    if (texte != "+x/+x") {
        return false;
    }
    effet.force = 1;
    effet.endurance = 1;
    return true;
}

// « can't block », « can attack … as though it didn't have defender » : mot-clé interne pour le tour
static bool lireInterdiction(const std::string& texte, Lecture& lecture) {
    static const std::vector<std::pair<std::string, int>> interdictions = {
        {" can't block this turn", mot_cle_ne_peut_pas_bloquer},
        {" can't be blocked this turn", mot_cle_imblocable},
        {" can't be blocked by creatures with power 2 or less this turn", mot_cle_imblocable_par_les_faibles},
        {" can attack this turn as though it didn't have defender", mot_cle_attaque_malgre_defenseur},
    };
    for (const std::pair<std::string, int>& interdiction : interdictions) {
        if (finitPar(texte, interdiction.first)) {
            Effet effet = unEffet(effet_donner_mot_cle);
            effet.valeur = interdiction.second;
            return lireSujet(texte.substr(0, texte.size() - interdiction.first.size()), lecture, effet) && (lecture.effets.push_back(effet), true);
        }
    }
    if (texte == "its activated abilities can't be activated this turn" && !lecture.effets.empty()) {
        Effet effet = lecture.effets.back();
        effet.genre = effet_donner_mot_cle;
        effet.valeur = mot_cle_capacites_bloquees;
        lecture.effets.push_back(effet);
        return true;
    }
    return false;
}

static bool lireModification(const std::string& texte, Lecture& lecture) {
    const std::string fin = " until end of turn";
    if (!finitPar(texte, fin)) {
        return false;
    }
    std::string corps = texte.substr(0, texte.size() - fin.size());
    const std::vector<std::string> verbes = {" gets ", " get ", " gains ", " gain "};
    for (const std::string& verbe : verbes) {
        int position = corps.find(verbe);
        if (position < 0) {
            continue;
        }
        Effet effet;
        if (!lireSujet(corps.substr(0, position), lecture, effet)) {
            return false;
        }
        std::string reste = corps.substr(position + verbe.size());
        if (verbe == " gains " || verbe == " gain ") {
            return lireMotsClesDonnes(reste, effet, lecture);
        }
        std::vector<std::string> parts = decouper(reste, " and gain");
        effet.genre = effet_bonus;
        if (!lireBonus(parts[0], effet) && !lireBonusX(parts[0], effet)) {
            return false;
        }
        lecture.effets.push_back(effet);
        return parts.size() == 1 || (parts.size() == 2 && lireMotsClesDonnes(parts[1].substr(parts[1][0] == 's' ? 2 : 1), effet, lecture));
    }
    return false;
}

static bool lireJeton(const std::string& texte, Lecture& lecture) {
    std::vector<std::string> morceaux = mots(texte);
    if (texte == "a 6/6 colorless beast artifact creature token") {
        Effet effet = unEffet(effet_creer_jeton, 1);
        effet.valeur = type_bete;
        lecture.effets.push_back(effet);
        return true;
    }
    if (texte == "an x/x colorless construct artifact creature token") {
        lecture.effets.push_back(unEffet(effet_creer_construct));       // X : « where x is … »
        return true;
    }
    if (morceaux.size() < 7 || morceaux[1] != "1/1" || morceaux[2] != "colorless" || morceaux[4] != "artifact" || morceaux[5] != "creature") {
        return false;
    }
    Effet effet;
    effet.genre = effet_creer_jeton;
    effet.quantite = lireNombre(morceaux[0]);
    std::string fin = texte.substr(texte.find(" creature ") + 10);
    if (morceaux[3] == "servo" && (fin == "token" || fin == "tokens")) {
        effet.valeur = type_servo;
    } else if (morceaux[3] == "thopter" && (fin == "token with flying" || fin == "tokens with flying")) {
        effet.valeur = type_thopter;
    }
    if (effet.quantite <= 0 || effet.valeur < 0) {
        return false;
    }
    lecture.effets.push_back(effet);
    return true;
}

// « 3 damage to target creature »
static bool lireDegats(const std::string& texte, Lecture& lecture) {
    int position = texte.find(" damage to ");
    if (position < 0) {
        return false;
    }
    Effet effet;
    effet.genre = effet_infliger_degats;
    effet.quantite = lireNombre(texte.substr(0, position));
    return effet.quantite >= 0 && lireSujet(texte.substr(position + 11), lecture, effet) && (lecture.effets.push_back(effet), true);
}

bool lireAction(const std::string& texte, const std::string& verbe, int genre, Lecture& lecture) {
    if (!commencePar(texte, verbe)) {
        return false;
    }
    Effet effet;
    effet.genre = genre;
    if (!lireSujet(texte.substr(verbe.size()), lecture, effet)) {
        return false;
    }
    lecture.effets.push_back(effet);
    return true;
}

static bool lireQuantite(const std::string& texte, const std::string& verbe, const std::string& fin, int genre, Lecture& lecture) {
    if (!commencePar(texte, verbe) || !finitPar(texte, fin) || texte.size() <= verbe.size() + fin.size()) {
        return false;
    }
    Effet effet;
    effet.genre = genre;
    effet.quantite = lireNombre(texte.substr(verbe.size(), texte.size() - verbe.size() - fin.size()));
    if (effet.quantite < 0) {
        return false;
    }
    lecture.effets.push_back(effet);
    return true;
}

static bool lireEnergie(const std::string& texte, const std::string& verbe, int genre, Lecture& lecture) {
    if (!commencePar(texte, verbe + "{e}")) {
        return false;
    }
    Effet effet;
    effet.genre = genre;
    for (const std::string& morceau : decouper(texte.substr(verbe.size()), "{e}")) {
        if (!morceau.empty()) {
            return false;
        }
    }
    effet.quantite = decouper(texte, "{e}").size() - 1;
    lecture.effets.push_back(effet);
    return true;
}

static bool lireProposition(std::string texte, Lecture& lecture);

// « you gain 1 life for each … », « where x is … » : nombre calculé à la résolution
static bool quantiteNommee(const std::string& texte, int& quantite) {
    static const std::vector<std::pair<std::string, int>> quantites = {
        {"creature destroyed this way", quantite_nombre_retenu},
        {"card returned to your hand this way", quantite_nombre_retenu},
        {"{e} paid this way", quantite_nombre_retenu},
        {"artifact you control", quantite_artefacts},
        {"the number of artifacts you control", quantite_artefacts},
        {"the number of creatures you control", quantite_creatures},
        {"creature you control with a +1/+1 counter on it", quantite_creatures_marquees},
        {"spell you've cast this turn", quantite_sorts_du_tour},
        {"the number of cards in your hand", quantite_main},
        {"this's power", quantite_force_source},
        {"its power", quantite_force_source},
        {"its toughness", quantite_endurance_cible},
        {"that spell's mana value", quantite_valeur_cause},
        {"that permanent's mana value", quantite_valeur_cible},
        {"the mana value of the sacrificed permanent", quantite_valeur_retenus},
        {"the exiled card's mana value", quantite_valeur_retenus},
    };
    for (const std::pair<std::string, int>& connue : quantites) {
        if (texte == connue.first) {
            quantite = connue.second;
            return true;
        }
    }
    return false;
}

// retire la partie calculée : le reste se lit avec quantité 0, ajoutée à la résolution
static bool lireQuantiteCalculee(const std::string& texte, Lecture& lecture) {
    struct Tournure {
        std::string debut;      // « … equal to »
        std::string avant;      // quantité imprimée, remplacée par 0
        std::string apres;
    };
    static const std::vector<Tournure> tournures = {
        {" for each ", "gain 1 life", "gain zero life"},
        {" for each ", "draw a card", "draw zero cards"},
        {" for each ", " gets -1/-1", " gets -1/-1"},
        {" equal to ", "deals damage", "deals zero damage"},
        {" equal to ", "deal damage", "deals zero damage"},
        {" equal to ", "loses life", "loses zero life"},
        {" equal to ", "gain life", "gain zero life"},
        {" equal to ", "draw cards", "draw zero cards"},
        {" equal to ", "pay an amount of {e}", "pay zero {e}"},
        {", where x is 3 plus ", "deals x damage", "deals 3 damage"},
        {", where x is ", "", ""},
    };
    for (const Tournure& tournure : tournures) {
        int position = texte.find(tournure.debut);
        int verbe = texte.find(tournure.avant);
        int quantite = quantite_fixe;
        if (position <= 0 || verbe < 0 || verbe > position || !quantiteNommee(texte.substr(position + tournure.debut.size()), quantite)) {
            continue;
        }
        int avant = lecture.effets.size();
        if (!lireProposition(remplacer(texte.substr(0, position), tournure.avant, tournure.apres), lecture)) {
            return false;
        }
        lecture.effets[avant].quantiteDe = quantite;
        if (quantite == quantite_valeur_cible || quantite == quantite_endurance_cible) {
            lecture.effets[avant].cible = 0;
        }
        return lecture.effets.size() == avant + 1;
    }
    return false;
}

// « if you control three or more artifacts, » : condition posée sur tous les effets qui suivent
static bool lireConditionDEffet(const std::string& texte, Lecture& lecture) {
    struct Condition {
        std::string texte;
        int condition;
        int nombre;
    };
    static const std::vector<Condition> conditions = {
        {"if it's an artifact creature, ", condition_cible_creature_artefact, 0},
        {"if you control no artifacts, ", condition_sans_artefact, 0},
        {"if you control an artifact, ", condition_artefact, 1},
        {"if you control three or more artifacts, ", condition_artefact, 3},
        {"if a creature is destroyed this way, ", condition_nombre_atteint, 1},
    };
    for (const Condition& condition : conditions) {
        if (!commencePar(texte, condition.texte)) {
            continue;
        }
        int avant = lecture.effets.size();
        if (!lireProposition(texte.substr(condition.texte.size()), lecture)) {
            return false;
        }
        for (int rang = avant; rang < lecture.effets.size(); rang++) {
            lecture.effets[rang].condition = condition.condition;
            lecture.effets[rang].nombreDeCondition = condition.nombre;
        }
        return true;
    }
    return false;
}

// « you may » : choix d'une carte → peut ne rien choisir ; sinon premier effet facultatif, suite si fait
static bool lireFacultatif(const std::string& texte, Lecture& lecture) {
    int avant = lecture.effets.size();
    if (!lireProposition(commencePar(texte, "have ") ? texte.substr(5) : texte, lecture)) {
        return false;
    }
    for (int rang = avant; rang < lecture.effets.size(); rang++) {
        Effet& effet = lecture.effets[rang];
        if (effet.genre == effet_reperer_lancables || effet.genre == effet_permettre_de_jouer) {
            return true;         // déjà une permission, sans question
        }
        if (effet.genre == effet_choisir) {
            effet.valeur = 0;
            return true;
        }
        effet.facultatif = rang == avant;
        effet.siFait = rang > avant;
    }
    return true;
}

static bool lireProposition(std::string texte, Lecture& lecture) {
    if (commencePar(texte, "you may ")) {
        return lireFacultatif(texte.substr(8), lecture);
    }
    if (commencePar(texte, "if you do, ") || commencePar(texte, "if you don't, ")) {
        const bool fait = commencePar(texte, "if you do, ");
        int avant = lecture.effets.size();
        if (avant == 0 || !lireProposition(texte.substr(fait ? 11 : 14), lecture)) {
            return false;
        }
        for (int rang = avant; rang < lecture.effets.size(); rang++) {
            lecture.effets[rang].siFait = fait;
            lecture.effets[rang].sinon = !fait;
        }
        return true;
    }
    if (lireConditionDEffet(texte, lecture) || lireQuantiteCalculee(texte, lecture)) {
        return true;
    }
    if (commencePar(texte, "you ")) {
        texte = texte.substr(4);
    }
    if (commencePar(texte, "it also ")) {
        texte = "it " + texte.substr(8);
    }
    if (commencePar(texte, "it deals ")) {
        texte = "this deals " + texte.substr(9);
    }
    if (lirePhraseFixe(texte, lecture) || lireActionSurCartes(texte, lecture)) {
        return true;
    }
    // « each opponent loses 1 life » : sujet devant le verbe
    for (const std::pair<std::string, int>& verbe : std::vector<std::pair<std::string, int>>{{" loses ", effet_perdre_vie}, {" gains ", effet_gagner_vie}}) {
        int position = texte.find(verbe.first);
        if (position > 0 && finitPar(texte, " life")) {
            Effet effet = unEffet(verbe.second, lireNombre(mots(texte.substr(position + verbe.first.size()))[0]));
            return effet.quantite >= 0 && lireSujet(texte.substr(0, position), lecture, effet) && (lecture.effets.push_back(effet), true);
        }
    }
    if (texte == "discard a card") {
        texte = "discard one cards";
    }
    if (texte == "draw a card") {
        texte = "draw one cards";
    }
    if (texte == "discards a card" || finitPar(texte, " discards a card")) {
        texte = texte.substr(0, texte.size() - 6) + "one cards";
    }
    int discards = texte.find(" discards ");
    if (discards > 0) {
        Effet effet;
        effet.genre = effet_defausser;
        std::vector<std::string> reste = mots(texte.substr(discards + 10));
        effet.quantite = reste.size() == 2 && reste[1] == "cards" ? lireNombre(reste[0]) : -1;
        return effet.quantite > 0 && lireSujet(texte.substr(0, discards), lecture, effet) && (lecture.effets.push_back(effet), true);
    }
    if (commencePar(texte, "this deals ")) {
        return lireDegats(texte.substr(11), lecture);
    }
    if (texte == "prevent all combat damage that would be dealt to players this turn") {
        Effet effet;
        effet.genre = effet_prevenir_combat;
        effet.sujet = sujet_controleur;
        lecture.effets.push_back(effet);
        return true;
    }
    if (commencePar(texte, "create ")) {
        return lireJeton(texte.substr(7), lecture);
    }
    int sur = texte.find(" counter");
    if (commencePar(texte, "put ") && sur > 0 && texte.find(" +1/+1") == sur - 6) {
        Effet effet;
        effet.genre = effet_compteurs;
        effet.quantite = lireNombre(texte.substr(4, sur - 10));
        int on = texte.find(" on ");
        return effet.quantite > 0 && on > 0 && lireSujet(texte.substr(on + 4), lecture, effet) && (lecture.effets.push_back(effet), true);
    }
    // 110.2 : sous le contrôle du propriétaire
    const std::string enJeu = " to the battlefield under its owner's control";
    if (commencePar(texte, "return ") && finitPar(texte, enJeu)) {
        return lireAction(texte.substr(0, texte.size() - enJeu.size()), "return ", effet_mettre_en_jeu, lecture);
    }
    const std::string retour = " to its owner's hand";
    if (commencePar(texte, "return ") && finitPar(texte, retour)) {
        return lireAction(texte.substr(0, texte.size() - retour.size()), "return ", effet_renvoyer_en_main, lecture);
    }
    // « return target A and target B to their owners' hands »
    const std::string retours = " to their owners' hands";
    if (commencePar(texte, "return ") && finitPar(texte, retours)) {
        for (const std::string& sujet : decouper(texte.substr(7, texte.size() - 7 - retours.size()), " and ")) {
            if (!lireAction("return " + sujet, "return ", effet_renvoyer_en_main, lecture)) {
                return false;
            }
        }
        return true;
    }
    return lireQuantite(texte, "draw ", " cards", effet_piocher, lecture) || lireQuantite(texte, "gain ", " life", effet_gagner_vie, lecture)
        || lireQuantite(texte, "lose ", " life", effet_perdre_vie, lecture) || lireQuantite(texte, "scry ", "", effet_regard, lecture)
        || lireQuantite(texte, "discard ", " cards", effet_defausser, lecture) || lireQuantite(texte, "pay ", " {e}", effet_perdre_energie, lecture)
        || lireEnergie(texte, "get ", effet_gagner_energie, lecture) || lireEnergie(texte, "pay ", effet_perdre_energie, lecture)
        || lireAction(texte, "destroy ", effet_detruire, lecture)
        || lireAction(texte, "exile ", effet_exiler, lecture) || lireAction(texte, "tap ", effet_engager, lecture)
        || lireAction(texte, "untap ", effet_degager, lecture) || lireAction(texte, "attach this to ", effet_attacher, lecture)
        || lireInterdiction(texte, lecture) || lireModification(texte, lecture);
}

static std::vector<std::string> propositions(const std::string& phrase) {
    std::vector<std::string> resultat;
    std::string separee = phrase;
    for (const std::string& suite : {" and you ", " and tap ", " and draw ", " and get {e}", " and remove "}) {
        // « you draw …, lose …, and get … » : liste, découpée plus bas
        const std::string verbe = suite.substr(5);
        if (phrase.find("," + suite) == std::string::npos) {
            separee = remplacer(separee, suite, ", then " + verbe);
        }
    }
    for (const std::string& partie : decouper(separee, ", then ")) {
        if (commencePar(partie, "you ") && !commencePar(partie, "you may ") && partie.find(", where ") == std::string::npos && partie.find(", ") != std::string::npos) {
            for (const std::string& morceau : decouper(remplacer(partie.substr(4), ", and ", ", "), ", ")) {
                resultat.push_back("you " + morceau);
            }
        } else {
            resultat.push_back(partie);
        }
    }
    return resultat;
}

// suite d'un « you may … » ou d'un « if you do, … » dans la même phrase : seulement si fait
static bool lirePhrase(std::string phrase, Lecture& lecture) {
    if (commencePar(phrase, "then ")) {
        phrase = phrase.substr(5);
    }
    if (lireRecherche(phrase, lecture)) {
        return true;
    }
    const std::vector<std::string> parties = propositions(phrase);
    bool sousCondition = false;
    for (const std::string& partie : parties) {
        int avant = lecture.effets.size();
        if (!lireProposition(partie, lecture)) {
            return false;
        }
        for (int rang = avant; rang < lecture.effets.size() && sousCondition; rang++) {
            lecture.effets[rang].siFait = true;
        }
        sousCondition = sousCondition || commencePar(partie, "if you do, ") || (avant < lecture.effets.size() && lecture.effets[avant].facultatif);
        if (avant < lecture.effets.size() && lecture.effets.back().genre == effet_energie_au_choix) {
            sousCondition = false;
        }
    }
    return true;
}

bool lireEffets(const std::string& texte, std::vector<Effet>& effets, std::vector<ExigenceDeCible>& cibles) {
    Lecture lecture;
    lecture.cibles = cibles;
    std::string corps = texte;
    while (!corps.empty() && (corps.back() == '.' || corps.back() == ' ')) {
        corps.pop_back();
    }
    if (!lireTextePropre(corps, lecture)) {
        for (const std::string& phrase : decouper(corps, ". ")) {
            if (!lirePhrase(phrase, lecture)) {
                return false;
            }
        }
    }
    effets.insert(effets.end(), lecture.effets.begin(), lecture.effets.end());
    cibles = lecture.cibles;
    return true;
}
