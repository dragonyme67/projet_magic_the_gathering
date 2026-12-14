#include "cartes/LectureEffets.hpp"

#include "cartes/LectureCibles.hpp"
#include "cartes/Traduction.hpp"
#include "codes/Types.hpp"

struct Lecture {
    std::vector<Effet> effets;
    std::vector<ExigenceDeCible> cibles;
};

static std::string remplacer(std::string texte, const std::string& ancien, const std::string& nouveau) {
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
    const std::vector<std::string> designations = {"this creature", "this artifact", "this enchantment", "this vehicle", "this land"};
    for (const std::string& designation : designations) {
        resultat = remplacer(resultat, designation, "this");
    }
    return remplacer(resultat, "\xe2\x88\x92", "-");     // signe moins typographique
}

static bool lireSujet(const std::string& texte, Lecture& lecture, Effet& effet) {
    if (texte == "this") {
        effet.sujet = sujet_source;
    } else if (texte == "it" || texte == "that creature") {
        effet.sujet = lecture.cibles.empty() ? sujet_source : sujet_cible;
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
        if (!lireCible(texte, exigence)) {
            return false;
        }
        lecture.cibles.push_back(exigence);
        effet.sujet = sujet_cible;
        effet.cible = lecture.cibles.size() - 1;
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
        if (!lireBonus(parts[0], effet)) {
            return false;
        }
        lecture.effets.push_back(effet);
        return parts.size() == 1 || (parts.size() == 2 && lireMotsClesDonnes(parts[1].substr(parts[1][0] == 's' ? 2 : 1), effet, lecture));
    }
    return false;
}

static bool lireJeton(const std::string& texte, Lecture& lecture) {
    std::vector<std::string> morceaux = mots(texte);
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

static bool lireAction(const std::string& texte, const std::string& verbe, int genre, Lecture& lecture) {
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

static bool lireEnergie(const std::string& texte, Lecture& lecture) {
    if (!commencePar(texte, "get {e}")) {
        return false;
    }
    Effet effet;
    effet.genre = effet_gagner_energie;
    for (const std::string& morceau : decouper(texte.substr(4), "{e}")) {
        if (!morceau.empty()) {
            return false;
        }
    }
    effet.quantite = decouper(texte, "{e}").size() - 1;
    lecture.effets.push_back(effet);
    return true;
}

static bool lireProposition(std::string texte, Lecture& lecture) {
    if (commencePar(texte, "you may ")) {
        int avant = lecture.effets.size();
        if (!lireProposition(texte.substr(8), lecture)) {
            return false;
        }
        for (int rang = avant; rang < lecture.effets.size(); rang++) {
            lecture.effets[rang].facultatif = true;
        }
        return true;
    }
    if (commencePar(texte, "you ")) {
        texte = texte.substr(4);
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
    // 110.2 : sous le contrôle du propriétaire ; « under your control », « tapped » : pas encore lus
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
        || lireEnergie(texte, lecture) || lireAction(texte, "destroy ", effet_detruire, lecture)
        || lireAction(texte, "exile ", effet_exiler, lecture) || lireAction(texte, "tap ", effet_engager, lecture)
        || lireAction(texte, "untap ", effet_degager, lecture) || lireAction(texte, "attach this to ", effet_attacher, lecture)
        || lireModification(texte, lecture);
}

static std::vector<std::string> propositions(const std::string& phrase) {
    std::vector<std::string> resultat;
    for (const std::string& partie : decouper(remplacer(phrase, " and you ", ", then you "), ", then ")) {
        if (commencePar(partie, "you ") && partie.find(", ") != std::string::npos) {
            for (const std::string& morceau : decouper(remplacer(partie.substr(4), ", and ", ", "), ", ")) {
                resultat.push_back("you " + morceau);
            }
        } else {
            resultat.push_back(partie);
        }
    }
    return resultat;
}

bool lireEffets(const std::string& texte, std::vector<Effet>& effets, std::vector<ExigenceDeCible>& cibles) {
    Lecture lecture;
    lecture.cibles = cibles;
    std::string corps = texte;
    while (!corps.empty() && (corps.back() == '.' || corps.back() == ' ')) {
        corps.pop_back();
    }
    for (const std::string& phrase : decouper(corps, ". ")) {
        for (const std::string& proposition : propositions(phrase)) {
            if (!lireProposition(proposition, lecture)) {
                return false;
            }
        }
    }
    effets.insert(effets.end(), lecture.effets.begin(), lecture.effets.end());
    cibles = lecture.cibles;
    return true;
}
