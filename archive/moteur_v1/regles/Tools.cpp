#include "Tools.hpp"
#include "magic/Capacite.hpp"


int genre_evt(const magic::Evenement& evenement) {
    if (evenement.type == "gagner_energie") return kEvtEnergie;
    if (evenement.type == "creer_jeton") return kEvtEntre;
    if (evenement.type == "deplacer" && evenement.parametres.at("arrivee") == static_cast<int>(magic::Zone::ChampDeBataille)) return kEvtEntre;
    if (evenement.type == "poser_compteur" && evenement.parametres.at("plus_un") == 1 && evenement.parametres.at("quantite") > 0) return kEvtCompteur;
    if (evenement.type == "declarer_attaquant") return kEvtAttaque;
    if (evenement.type == "deplacer" && evenement.parametres.at("origine") == static_cast<int>(magic::Zone::ChampDeBataille) && evenement.parametres.at("arrivee") == static_cast<int>(magic::Zone::Cimetiere)) return kEvtMeurt;
    if (evenement.type == "lancer_sort") return kEvtSort;
    if (evenement.type == "debut_etape" && evenement.parametres.at("etape") == static_cast<int>(magic::Etape::Entretien)) return kEvtEntretien;
    if (evenement.type == "debut_etape" && evenement.parametres.at("etape") == static_cast<int>(magic::Etape::Fin)) return kEvtFinDeTour;
    if (evenement.type == "piocher") return kEvtPioche;
    return kEvtAucun;
}

int joueur_evt(const magic::Etat& etat, const magic::Evenement& evenement) {
    if (evenement.type == "deplacer") return etat.objets[evenement.parametres.at("objet")].controleur;
    if (evenement.type == "poser_compteur") return etat.objets[evenement.parametres.at("cible")].controleur;
    if (evenement.parametres.count("joueur") == 0) return -1;
    return evenement.parametres.at("joueur");
}

int objet_evt(const magic::Evenement& evenement) {
    const std::string cle = evenement.type == "poser_compteur" ? "cible" : "objet";
    if (evenement.parametres.count(cle) == 0) return -1;
    return evenement.parametres.at(cle);
}

bool est_artefact_ou_artisan(const magic::Etat& etat, int objet) {
    if (!etat.objetValide(objet)) return false;
    return a_le_type(etat, objet, "Artifact") || a_le_type(etat, objet, "Artificer");
}


bool bibliotheque_vide(const magic::Etat& etat, int joueur) {
    return etat.joueurs[joueur].zone(magic::Zone::Bibliotheque).empty();
}

void refuser(Verdict& verdict, const std::string& regle) {
    if (verdict.regle.empty()) verdict.regle = regle;
}

bool phase_principale(const magic::Etat& etat) {
    return etat.etape == magic::Etape::Principale1 || etat.etape == magic::Etape::Principale2;
}

bool dans_la_main(const magic::Etat& etat, int joueur, int objet) {
    if (!etat.joueurValide(joueur) || !etat.objetValide(objet)) return false;
    const magic::Objet& carte = etat.objets[objet];
    return carte.zone == magic::Zone::Main && carte.proprietaire == joueur;
}

bool est_un_terrain(const magic::Etat& etat, int objet) {
    return etat.objetValide(objet) && etat.objets[objet].carte->estTerrain();
}

int terrains_joues(const magic::Etat& etat, int joueur) {
    if (!etat.joueurValide(joueur)) return 0;
    return etat.joueurs[joueur].terrainsJoues;
}

bool sur_le_champ(const magic::Etat& etat, int joueur, int objet) {
    if (!etat.joueurValide(joueur) || !etat.objetValide(objet)) return false;
    const magic::Objet& carte = etat.objets[objet];
    return carte.zone == magic::Zone::ChampDeBataille && carte.proprietaire == joueur;
}

bool deja_engage(const magic::Etat& etat, int objet) {
    return etat.objetValide(objet) && etat.objets[objet].engage;
}

int nb_couleurs_mana(const magic::Etat& etat, int objet) {
    if (!etat.objetValide(objet)) return 0;
    return etat.objets[objet].carte->manaProductible().size();
}

bool produit_mana(const magic::Etat& etat, int objet, int mana) {
    if (!etat.objetValide(objet)) return false;
    const std::vector<magic::Mana> possibles = etat.objets[objet].carte->manaProductible();
    for (magic::Mana m : possibles) {
        if (static_cast<int>(m) == mana) return true;
    }
    return false;
}

// l'effet continu s'applique-t-il à cet objet ? (type d'origine seulement : pas de récursion)
static bool effet_s_applique(const magic::Etat& etat, const magic::EffetContinu& effet, int objet) {
    const magic::Objet& cible = etat.objets[objet];
    if (cible.zone != magic::Zone::ChampDeBataille) return false;
    const bool a_une_source = effet.source != magic::kAucunObjet;
    if (effet.duree == magic::DureeEffet::TantQueSource && (!a_une_source || etat.objets[effet.source].zone != magic::Zone::ChampDeBataille)) return false;

    if (effet.portee == magic::PorteeEffet::Objet) return effet.cible == objet;
    if (effet.portee == magic::PorteeEffet::ObjetAttache) return a_une_source && etat.objets[effet.source].attacheA == objet;
    if (effet.portee == magic::PorteeEffet::AutresCreaturesDuControleur && (!a_une_source || objet == effet.source || cible.controleur != etat.objets[effet.source].controleur)) return false;
    return cible.carte->ligneType.find("Creature") != std::string::npos;  // npos = introuvable
}

bool a_le_type(const magic::Etat& etat, int objet, const std::string& type) {
    if (!etat.objetValide(objet)) return false;
    if (etat.objets[objet].carte->ligneType.find(type) != std::string::npos) return true;  // npos = introuvable
    for (const magic::EffetContinu& effet : etat.effets) {
        if (effet.genre == magic::GenreEffet::Type && effet.valeur == type && effet_s_applique(etat, effet, objet)) return true;
    }
    return false;
}

bool a_un_mot_cle(const magic::Etat& etat, int objet, const std::string& mot) {
    if (!etat.objetValide(objet)) return false;
    if (etat.objets[objet].carte->aMotCle(mot)) return true;
    for (const magic::EffetContinu& effet : etat.effets) {
        if (effet.genre == magic::GenreEffet::MotCle && effet.valeur == mot && effet_s_applique(etat, effet, objet)) return true;
    }
    return false;
}

bool est_un_ephemere(const magic::Etat& etat, int objet) {
    return a_le_type(etat, objet, "Instant");
}

bool est_un_permanent_controle(const magic::Etat& etat, int joueur, int objet) {
    if (!etat.joueurValide(joueur) || !etat.objetValide(objet)) return false;
    const magic::Objet& carte = etat.objets[objet];
    return carte.zone == magic::Zone::ChampDeBataille && carte.controleur == joueur;
}

// dernier tour de son contrôleur : celui en cours si c'est le sien, sinon le précédent
bool a_le_mal_d_invocation(const magic::Etat& etat, int objet) {
    if (!a_le_type(etat, objet, "Creature") || a_un_mot_cle(etat, objet, "Haste")) return false;
    const magic::Objet& carte = etat.objets[objet];
    const int dernierTour = etat.joueurActif == carte.controleur ? etat.tour : etat.tour - 1;
    return carte.entreEnJeuAuTour >= dernierTour;
}

// éphémère ou « Flash » : à tout moment avec la priorité ; sinon phase principale, pile vide, son tour
bool peut_etre_lance_maintenant(const magic::Etat& etat, int joueur, int objet) {
    if (est_un_ephemere(etat, objet) || a_un_mot_cle(etat, objet, "Flash")) return true;
    return etat.joueurActif == joueur && phase_principale(etat) && etat.pile.empty();
}

int nb_artefacts(const magic::Etat& etat, int joueur) {
    int nombre = 0;
    for (const magic::Objet& objet : etat.objets) {
        if (objet.zone == magic::Zone::ChampDeBataille && objet.controleur == joueur && a_le_type(etat, objet.id, "Artifact")) ++nombre;
    }
    return nombre;
}

magic::Cout cout_effectif(const magic::Etat& etat, int joueur, int objet) {
    magic::Cout cout = magic::analyserCout(etat.objets[objet].carte->coutMana);
    if (a_un_mot_cle(etat, objet, "Affinity")) {
        const int reduction = nb_artefacts(etat, joueur);
        cout.generique -= reduction < cout.generique ? reduction : cout.generique;
    }
    return cout;
}

static bool genre_attendu(const magic::Exigence& exigence, magic::GenreCible genre) {
    for (magic::GenreCible g : exigence.genres) {
        if (g == genre) return true;
    }
    return false;
}

static const char* typeDuGenre(magic::GenreCible genre) {
    switch (genre) {
        case magic::GenreCible::Creature: return "Creature";
        case magic::GenreCible::Planeswalker: return "Planeswalker";
        case magic::GenreCible::Artefact: return "Artifact";
        case magic::GenreCible::Enchantement: return "Enchantment";
        case magic::GenreCible::Terrain: return "Land";
        case magic::GenreCible::Ephemere: return "Instant";
        case magic::GenreCible::Rituel: return "Sorcery";
        default: return "";
    }
}

static bool aUnDesTypes(const magic::Etat& etat, int objet, const std::vector<magic::GenreCible>& genres) {
    for (magic::GenreCible genre : genres) {
        const std::string type = typeDuGenre(genre);
        if (!type.empty() && a_le_type(etat, objet, type)) return true;
    }
    return false;
}

bool cible_legale(const magic::Etat& etat, int lanceur, int source, const magic::Exigence& exigence, const magic::Cible& cible) {
    if (cible.joueur) {
        if (!genre_attendu(exigence, magic::GenreCible::Joueur) || !etat.joueurValide(cible.id)) return false;
        if (exigence.controleur == 1) return cible.id == lanceur;
        if (exigence.controleur == 2) return cible.id != lanceur;
        return true;
    }

    if (!etat.objetValide(cible.id) || cible.id == source) return false;
    const magic::Objet& objet = etat.objets[cible.id];
    if (aUnDesTypes(etat, cible.id, exigence.exclus)) return false;  // « nonland permanent », « noncreature spell »
    if (objet.zone == magic::Zone::Pile) {
        if (!genre_attendu(exigence, magic::GenreCible::Sort)) return false;
        return exigence.typesDuSort.empty() || aUnDesTypes(etat, cible.id, exigence.typesDuSort);  // « creature spell »
    }
    if (objet.zone != magic::Zone::ChampDeBataille) return false;

    if (exigence.controleur == 1 && objet.controleur != lanceur) return false;
    if (exigence.controleur == 2 && objet.controleur == lanceur) return false;
    if (objet.controleur != lanceur && a_un_mot_cle(etat, cible.id, "Hexproof")) return false;

    if (genre_attendu(exigence, magic::GenreCible::Permanent)) return true;
    return aUnDesTypes(etat, cible.id, exigence.genres);
}

std::vector<magic::Cible> cibles_possibles(const magic::Etat& etat, int lanceur, int source, const magic::Exigence& exigence) {
    std::vector<magic::Cible> possibles;
    for (magic::JoueurId id = 0; id < etat.nbJoueurs(); ++id) {
        const magic::Cible cible = magic::Cible::deJoueur(id);
        if (cible_legale(etat, lanceur, source, exigence, cible)) possibles.push_back(cible);
    }
    for (const magic::Objet& objet : etat.objets) {
        const magic::Cible cible = magic::Cible::deObjet(objet.id);
        if (cible_legale(etat, lanceur, source, exigence, cible)) possibles.push_back(cible);
    }
    return possibles;
}



static int valeur_imprimee(const std::string& texte) {
    if (texte.empty() || texte[0] < '0' || texte[0] > '9') return 0;
    return std::stoi(texte);
}

static int compteur(const magic::Etat& etat, int objet, const std::string& nom) {
    const std::map<std::string, int>& compteurs = etat.objets[objet].compteurs;
    return compteurs.count(nom) == 0 ? 0 : compteurs.at(nom);
}

// somme des bonus des effets continus ; `force` : vrai pour la force, faux pour l'endurance
static int bonus_des_effets(const magic::Etat& etat, int objet, bool force) {
    int bonus = 0;
    for (const magic::EffetContinu& effet : etat.effets) {
        if (effet.genre == magic::GenreEffet::Statistiques && effet_s_applique(etat, effet, objet)) bonus += force ? effet.force : effet.endurance;
    }
    return bonus;
}

int force_courante(const magic::Etat& etat, int objet) {
    return valeur_imprimee(etat.objets[objet].carte->force) + compteur(etat, objet, "+1/+1") - compteur(etat, objet, "-1/-1") + bonus_des_effets(etat, objet, true);
}

int endurance_courante(const magic::Etat& etat, int objet) {
    return valeur_imprimee(etat.objets[objet].carte->endurance) + compteur(etat, objet, "+1/+1") - compteur(etat, objet, "-1/-1") + bonus_des_effets(etat, objet, false);
}

bool peut_attaquer(const magic::Etat& etat, int objet) {
    if (!etat.objetValide(objet)) return false;
    const magic::Objet& carte = etat.objets[objet];
    if (carte.zone != magic::Zone::ChampDeBataille || carte.engage) return false;
    if (!a_le_type(etat, objet, "Creature") || a_le_mal_d_invocation(etat, objet)) return false;
    return !a_un_mot_cle(etat, objet, "Defender");
}

bool existe_attaquant_possible(const magic::Etat& etat, int joueur) {
    for (const magic::Objet& objet : etat.objets) {
        if (objet.controleur == joueur && peut_attaquer(etat, objet.id)) return true;
    }
    return false;
}

static bool peut_bloquer_en_general(const magic::Etat& etat, int objet) {
    const magic::Objet& carte = etat.objets[objet];
    return carte.zone == magic::Zone::ChampDeBataille && !carte.engage && a_le_type(etat, objet, "Creature");
}

bool existe_bloqueur_possible(const magic::Etat& etat, int joueur) {
    for (const magic::Objet& objet : etat.objets) {
        if (objet.controleur == joueur && peut_bloquer_en_general(etat, objet.id)) return true;
    }
    return false;
}

bool peut_bloquer(const magic::Etat& etat, int bloqueur, int attaquant) {
    if (!etat.objetValide(bloqueur) || !etat.objetValide(attaquant) || !peut_bloquer_en_general(etat, bloqueur)) return false;
    if (a_un_mot_cle(etat, attaquant, "Flying")) {
        return a_un_mot_cle(etat, bloqueur, "Flying") || a_un_mot_cle(etat, bloqueur, "Reach");
    }
    return true;
}

bool a_l_initiative(const magic::Etat& etat, int objet) {
    return a_un_mot_cle(etat, objet, "First strike") || a_un_mot_cle(etat, objet, "Double strike");
}

bool inflige_des_degats_dans(const magic::Etat& etat, int objet, magic::Etape etape) {
    if (etape == magic::Etape::DegatsInitiative) return a_l_initiative(etat, objet);
    return !a_un_mot_cle(etat, objet, "First strike") || a_un_mot_cle(etat, objet, "Double strike");
}

int degats_letaux(const magic::Etat& etat, int source, int cible) {
    const int restant = endurance_courante(etat, cible) - etat.objets[cible].degats;
    if (restant <= 0) return 0;
    return a_un_mot_cle(etat, source, "Deathtouch") ? 1 : restant;
}

bool est_dans_le_combat(const magic::Etat& etat, int objet) {
    for (const magic::Attaque& attaque : etat.combat.attaques) {
        if (attaque.attaquant == objet) return true;
        for (magic::ObjetId bloqueur : attaque.bloqueurs) {
            if (bloqueur == objet) return true;
        }
    }
    return false;
}

bool y_a_t_il_un_combat(const magic::Etat& etat) {
    return !etat.combat.attaques.empty();
}

bool une_creature_a_l_initiative(const magic::Etat& etat) {
    for (const magic::Attaque& attaque : etat.combat.attaques) {
        if (a_l_initiative(etat, attaque.attaquant)) return true;
        for (magic::ObjetId bloqueur : attaque.bloqueurs) {
            if (a_l_initiative(etat, bloqueur)) return true;
        }
    }
    return false;
}

int nb_compteurs(const magic::Etat& etat, int objet, const std::string& nom) {
    return compteur(etat, objet, nom);
}

int energie_de(const magic::Etat& etat, int joueur) {
    return etat.joueurValide(joueur) ? etat.joueurs[joueur].energie : 0;
}

bool mode_bac(const magic::Etat& etat) {
    return etat.modeBac;
}

bool peut_annuler_mana(const magic::Etat& etat, int joueur, int objet) {
    if (!etat.joueurValide(joueur) || !etat.objetValide(objet)) return false;
    const magic::Mana mana = etat.objets[objet].manaProduit;
    if (mana == magic::Mana::Nombre) return false;
    return etat.joueurs[joueur].reserve[static_cast<int>(mana)] > 0;
}

void ne_pas_traiter(bool& traite) {
    traite = false;
}

bool peut_payer(const magic::Etat& etat, int joueur, int montant) {
    int total = 0;
    for (int i = 0; i < magic::kNbMana; ++i) total += etat.joueurs[joueur].reserve[i];
    return total >= montant;
}

void payer_mana(magic::Operation& op, int joueur, int source, int montant) {
    std::vector<int> depense(magic::kNbMana, 0);
    int reste = montant;
    for (int i = 0; i < magic::kNbMana && reste > 0; ++i) {
        const int disponible = op.etat.joueurs[joueur].reserve[i];
        const int pris = disponible < reste ? disponible : reste;
        depense[i] = pris;
        reste -= pris;
    }
    op.payerMana(joueur, source, depense);
}

void choisir_une_creature(magic::Operation& op, int joueur, int source, int capacite) {
    std::vector<int> options;
    for (const magic::Objet& objet : op.etat.objets) {
        if (objet.zone == magic::Zone::ChampDeBataille && objet.controleur == joueur && objet.carte->estCreature()) options.push_back(objet.id);
    }
    if (options.empty()) return;
    op.demanderChoix(magic::GenreChoix::Cible, joueur, options, 1, 1, source);
    magic::ElementPile element;
    element.source = source;
    element.controleur = joueur;
    element.capacite = capacite;
    op.etat.choix.element = element;
}

bool en_jeu(const magic::Etat& etat, int objet) {
    return etat.objetValide(objet) && etat.objets[objet].zone == magic::Zone::ChampDeBataille;
}

int valeur_de_mana(const magic::Etat& etat, int objet) {
    return magic::analyserCout(etat.objets[objet].carte->coutMana).total(0);
}



void donner_mot_cle(magic::Operation& op, int objet, const std::string& mot) {
    magic::EffetContinu effet;
    effet.source = objet;
    effet.cible = objet;
    effet.genre = magic::GenreEffet::MotCle;
    effet.valeur = mot;
    effet.duree = magic::DureeEffet::FinDuTour;
    op.ajouterEffet(effet);
}