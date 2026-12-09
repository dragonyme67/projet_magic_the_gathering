#include "magic/ArbitreBasique.hpp"

#include <stdexcept>

#include "Tools.hpp"
#include "magic/Capacite.hpp"
#include "magic/Operation.hpp"
#include "magic/Script.hpp"

namespace magic {

static const char* const kRegles[] = {
    "joueur_inconnu",
    "objet_inconnu",
    "zone_inconnue",
    "action_debug",
    "partie_terminee",
    "mise_en_place_en_cours",
    "pas_a_vous_de_decider",
    "mulligan_impossible",
    "pas_de_mise_en_place",
    "choix_en_attente",
    "aucun_choix",
    "pas_a_vous_de_choisir",
    "choix_hors_options",
    "choix_nombre",
    "declaration_en_attente",
    "pas_de_declaration",
    "attaquant_pas_a_vous",
    "attaquant_pas_creature",
    "attaquant_engage",
    "attaquant_mal_d_invocation",
    "attaquant_defenseur",
    "attaquant_double",
    "cible_attaque_invalide",
    "bloqueur_pas_a_vous",
    "bloqueur_pas_creature",
    "bloqueur_engage",
    "bloqueur_double",
    "pas_un_attaquant",
    "bloqueur_vol",
    "menace",
    "repartition_hors_etape",
    "repartition_pas_a_vous",
    "repartition_pas_bloque",
    "repartition_nombre",
    "repartition_somme",
    "repartition_pietinement",
    "repartition_letal",
    "lien_de_vie",
    "perte_vie",
    "perte_pioche",
    "mort_degats_letaux",
    "mort_contact_mortel",
    "mort_endurance_nulle",
    "mort_loyaute_nulle",
    "regle_des_legendes",
    "gagner_vie",
    "victoire",
    "partie_nulle",
    "pas_la_priorite",
    "terrain_hors_phase",
    "terrain_pile_non_vide",
    "terrain_pas_en_main",
    "terrain_pas_un_terrain",
    "terrain_deja_joue",
    "terrain_pas_en_jeu",
    "terrain_pas_engage",
    "mana_deja_depense",
    "sort_pas_en_main",
    "sort_est_un_terrain",
    "sort_timing",
    "capacite_timing",
    "loyaute_deja_activee",
    "loyaute_insuffisante",
    "equipage_pas_vehicule",
    "equipage_pas_a_vous",
    "equipage_pas_creature",
    "equipage_engage",
    "equipage_double",
    "equipage_insuffisant",
    "jeton_disparait",
    "aura_orpheline",
    "capacite_inconnue",
    "capacite_non_supportee",
    "capacite_pas_en_jeu",
    "capacite_engagee",
    "capacite_mal_d_invocation",
    "mode_invalide",
    "nombre_de_cibles",
    "cible_illegale",
    "echec_cible",
    "x_invalide",
    "energie_insuffisante",
    "paiement_invalide",
    "mana_insuffisant",
    "mana_pas_en_jeu",
    "mana_mal_d_invocation",
    "mana_aucune_capacite",
    "mana_deja_engage",
    "mana_a_choisir",
    "mana_impossible",
};

std::vector<std::string> ArbitreBasique::regles() {
    std::vector<std::string> noms;
    for (const char* nom : kRegles) noms.push_back(nom);
    return noms;
}

static Verdict refuser(const std::string& regle) {
    bool connue = false;
    for (const char* nom : kRegles) {
        if (regle == nom) connue = true;
    }
    if (!connue) throw std::logic_error("Règle absente de la liste de l'arbitre : " + regle);

    Verdict verdict;
    verdict.regle = regle;
    return verdict;
}

static bool estActionDebug(TypeAction type) {
    return type == TypeAction::Piocher || type == TypeAction::Deplacer || type == TypeAction::Engager ||
           type == TypeAction::ChangerVie || type == TypeAction::FinDuTour ||
           type == TypeAction::Empiler || type == TypeAction::Surveiller;
}

static bool utiliseUnObjet(TypeAction type) {
    return type == TypeAction::Deplacer || type == TypeAction::Engager || type == TypeAction::Degager ||
           type == TypeAction::Empiler || type == TypeAction::LancerSort || type == TypeAction::JouerTerrain || type == TypeAction::RepartirDegats || type == TypeAction::ActiverCapacite || type == TypeAction::Piloter || type == TypeAction::ActiverCapaciteMana;
}

static Verdict verifierChoix(const Etat& etat, JoueurId joueur, const Action& action) {
    const ChoixEnAttente& choix = etat.choix;
    if (!choix.actif) return refuser("aucun_choix");
    if (joueur != choix.joueur) return refuser("pas_a_vous_de_choisir");

    const int nombre = action.choix.size();
    for (int i = 0; i < nombre; ++i) {
        bool propose = false;
        for (int option : choix.options) {
            if (option == action.choix[i]) propose = true;
        }
        for (int j = 0; j < i; ++j) {
            if (action.choix[j] == action.choix[i]) propose = false;
        }
        if (!propose) return refuser("choix_hors_options");
    }
    if (nombre < choix.min || nombre > choix.max) {
        Verdict verdict = refuser("choix_nombre");
        verdict.parametres["min"] = choix.min;
        verdict.parametres["max"] = choix.max;
        return verdict;
    }
    return Verdict();
}

static Verdict verifierCibles(const Etat& etat, JoueurId joueur, ObjetId source, const std::vector<Exigence>& exigences, const std::vector<Cible>& cibles) {
    if (cibles.size() != exigences.size()) {
        Verdict verdict = refuser("nombre_de_cibles");
        verdict.parametres["attendu"] = exigences.size();
        verdict.parametres["donne"] = cibles.size();
        return verdict;
    }
    const int nombre = exigences.size();
    for (int i = 0; i < nombre; ++i) {
        bool dejaChoisie = false;
        for (int j = 0; j < i && exigences[i].differente; ++j) {
            if (cibles[j].joueur == cibles[i].joueur && cibles[j].id == cibles[i].id) dejaChoisie = true;
        }
        if (dejaChoisie || !cible_legale(etat, joueur, source, exigences[i], cibles[i])) {
            Verdict verdict = refuser("cible_illegale");
            verdict.parametres["index"] = i + 1;
            return verdict;
        }
    }
    return Verdict();
}

// {X}, énergie et mana : le joueur peut-il payer ce coût ?
static Verdict verifierPaiement(const Etat& etat, JoueurId joueur, const Cout& cout, const Action& action) {
    if (action.x < 0 || (action.x > 0 && cout.x == 0)) return refuser("x_invalide");
    if (cout.energie > etat.joueurs[joueur].energie) {
        Verdict verdict = refuser("energie_insuffisante");
        verdict.parametres["manque"] = cout.energie - etat.joueurs[joueur].energie;
        return verdict;
    }

    const std::vector<int>& reserve = etat.joueurs[joueur].reserve;
    if (!action.paiement.empty()) {
        if (!depenseValide(reserve, cout, action.x, action.paiement)) return refuser("paiement_invalide");
        return Verdict();
    }
    std::vector<int> depense;
    int manque = 0;
    if (!payerCout(reserve, cout, action.x, depense, manque)) {
        Verdict verdict = refuser("mana_insuffisant");
        verdict.parametres["manque"] = manque;
        return verdict;
    }
    return Verdict();
}

static Verdict refusDeLInstance(const std::string& regle, ObjetId objet) {
    Verdict verdict = refuser(regle);
    verdict.parametres["objet"] = objet;
    return verdict;
}

static Verdict verifierCapaciteDeMana(const Etat& etat, JoueurId joueur, const Action& action) {
    if (!est_un_permanent_controle(etat, joueur, action.objet)) return refuser("mana_pas_en_jeu");

    std::vector<Capacite> capacitesDeMana;
    for (const Capacite& capacite : lireCapacites(*etat.objets[action.objet].carte)) {
        if (capacite.genre == GenreCapacite::Mana) capacitesDeMana.push_back(capacite);
    }
    if (action.capacite < 0 || action.capacite >= static_cast<int>(capacitesDeMana.size())) return refuser("mana_aucune_capacite");

    const Capacite& capacite = capacitesDeMana[action.capacite];
    if (!capacite.supportee) return refuser("capacite_non_supportee");
    if (capacite.cout.engager) {
        if (deja_engage(etat, action.objet)) return refuser("mana_deja_engage");
        if (a_le_mal_d_invocation(etat, action.objet)) return refuser("mana_mal_d_invocation");
    }
    if (capacite.cout.energie > energie_de(etat, joueur)) {
        Verdict verdict = refuser("energie_insuffisante");
        verdict.parametres["manque"] = capacite.cout.energie - energie_de(etat, joueur);
        return verdict;
    }

    const std::vector<Mana> possibles = capacite.mana();
    if (possibles.size() > 1 && action.mana == Mana::Nombre) return refuser("mana_a_choisir");
    if (action.mana != Mana::Nombre) {
        bool produit = false;
        for (Mana mana : possibles) {
            if (mana == action.mana) produit = true;
        }
        if (!produit) return refuser("mana_impossible");
    }
    return Verdict();
}

static Verdict verifierPilotage(const Etat& etat, JoueurId joueur, const Action& action) {
    const Carte& carte = *etat.objets[action.objet].carte;
    if (!est_un_permanent_controle(etat, joueur, action.objet) || carte.valeurMotCle("Crew") < 0) return refuser("equipage_pas_vehicule");

    int puissance = 0;
    const int nombre = action.choix.size();
    for (int i = 0; i < nombre; ++i) {
        const ObjetId creature = action.choix[i];
        if (!etat.objetValide(creature)) return refuser("objet_inconnu");
        if (!est_un_permanent_controle(etat, joueur, creature)) return refusDeLInstance("equipage_pas_a_vous", creature);
        if (!a_le_type(etat, creature, "Creature")) return refusDeLInstance("equipage_pas_creature", creature);
        if (deja_engage(etat, creature)) return refusDeLInstance("equipage_engage", creature);
        for (int j = 0; j < i; ++j) {
            if (action.choix[j] == creature) return refusDeLInstance("equipage_double", creature);
        }
        puissance += force_courante(etat, creature);
    }
    if (puissance < carte.valeurMotCle("Crew")) {
        Verdict verdict = refuser("equipage_insuffisant");
        verdict.parametres["manque"] = carte.valeurMotCle("Crew") - puissance;
        return verdict;
    }
    return Verdict();
}

static Verdict verifierCapacite(const Etat& etat, JoueurId joueur, const Action& action) {
    if (!est_un_permanent_controle(etat, joueur, action.objet)) return refuser("capacite_pas_en_jeu");
    const std::vector<Capacite> capacites = lireCapacites(*etat.objets[action.objet].carte);
    if (action.capacite < 0 || action.capacite >= static_cast<int>(capacites.size()) ||
        (capacites[action.capacite].genre != GenreCapacite::Activee && capacites[action.capacite].genre != GenreCapacite::Loyaute)) {
        return refuser("capacite_inconnue");
    }
    const Capacite& capacite = capacites[action.capacite];
    if (!capacite.supportee) return refuser("capacite_non_supportee");
    if (capacite.genre == GenreCapacite::Loyaute) {
        if (etat.objets[action.objet].activeAuTour == etat.tour) return refuser("loyaute_deja_activee");
        if (nb_compteurs(etat, action.objet, "loyaute") + capacite.loyaute < 0) return refuser("loyaute_insuffisante");
    }
    if (capacite.rituel && !(etat.joueurActif == joueur && phase_principale(etat) && etat.pile.empty())) return refuser("capacite_timing");
    if (capacite.cout.engager) {
        if (deja_engage(etat, action.objet)) return refuser("capacite_engagee");
        if (a_le_mal_d_invocation(etat, action.objet)) return refuser("capacite_mal_d_invocation");
    }
    const Verdict cibles = verifierCibles(etat, joueur, action.objet, lireExigencesDeLEffet(capacite.effet), action.cibles);
    if (cibles.refuse()) return cibles;
    return verifierPaiement(etat, joueur, capacite.cout, action);
}

static Verdict verifierAttaquants(const Etat& etat, JoueurId joueur, const Action& action) {
    const int nombre = action.liens.size();
    for (int i = 0; i < nombre; ++i) {
        const Lien& lien = action.liens[i];
        const ObjetId objet = lien.de;
        if (!etat.objetValide(objet)) return refuser("objet_inconnu");
        if (!est_un_permanent_controle(etat, joueur, objet)) return refusDeLInstance("attaquant_pas_a_vous", objet);
        if (!a_le_type(etat, objet, "Creature")) return refusDeLInstance("attaquant_pas_creature", objet);
        if (deja_engage(etat, objet)) return refusDeLInstance("attaquant_engage", objet);
        if (a_le_mal_d_invocation(etat, objet)) return refusDeLInstance("attaquant_mal_d_invocation", objet);
        if (a_un_mot_cle(etat, objet, "Defender")) return refusDeLInstance("attaquant_defenseur", objet);
        for (int j = 0; j < i; ++j) {
            if (action.liens[j].de == objet) return refusDeLInstance("attaquant_double", objet);
        }

        bool valide = false;
        if (lien.vers.joueur) {
            valide = etat.joueurValide(lien.vers.id) && lien.vers.id != joueur;
        } else if (etat.objetValide(lien.vers.id)) {
            valide = a_le_type(etat, lien.vers.id, "Planeswalker") && est_un_permanent_controle(etat, etat.objets[lien.vers.id].controleur, lien.vers.id) &&
                     etat.objets[lien.vers.id].controleur != joueur;
        }
        if (!valide) return refusDeLInstance("cible_attaque_invalide", objet);
    }
    return Verdict();
}

static Verdict verifierBloqueurs(const Etat& etat, JoueurId joueur, const Action& action) {
    const int nombre = action.liens.size();
    for (int i = 0; i < nombre; ++i) {
        const ObjetId bloqueur = action.liens[i].de;
        const ObjetId attaquant = action.liens[i].vers.id;
        if (!etat.objetValide(bloqueur) || !etat.objetValide(attaquant)) return refuser("objet_inconnu");
        if (!est_un_permanent_controle(etat, joueur, bloqueur)) return refusDeLInstance("bloqueur_pas_a_vous", bloqueur);
        if (!a_le_type(etat, bloqueur, "Creature")) return refusDeLInstance("bloqueur_pas_creature", bloqueur);
        if (deja_engage(etat, bloqueur)) return refusDeLInstance("bloqueur_engage", bloqueur);
        for (int j = 0; j < i; ++j) {
            if (action.liens[j].de == bloqueur) return refusDeLInstance("bloqueur_double", bloqueur);
        }

        bool attaque = false;
        for (const Attaque& a : etat.combat.attaques) {
            if (a.attaquant == attaquant) attaque = true;
        }
        if (action.liens[i].vers.joueur || !attaque) return refusDeLInstance("pas_un_attaquant", attaquant);
        if (!peut_bloquer(etat, bloqueur, attaquant)) return refusDeLInstance("bloqueur_vol", bloqueur);
    }

    for (const Attaque& a : etat.combat.attaques) {
        int bloqueurs = 0;
        for (const Lien& lien : action.liens) {
            if (lien.vers.id == a.attaquant) ++bloqueurs;
        }
        if (bloqueurs == 1 && a_un_mot_cle(etat, a.attaquant, "Menace")) return refusDeLInstance("menace", a.attaquant);
    }
    return Verdict();
}

static Verdict verifierDeclaration(const Etat& etat, JoueurId joueur, const Action& action) {
    const Declaration voulue = action.type == TypeAction::DeclarerAttaquants ? Declaration::Attaquants : Declaration::Bloqueurs;
    if (etat.declaration != voulue || joueur != etat.joueurAttendu) return refuser("pas_de_declaration");
    return voulue == Declaration::Attaquants ? verifierAttaquants(etat, joueur, action) : verifierBloqueurs(etat, joueur, action);
}

// dégâts à répartir avant les dégâts de combat : un nombre par bloqueur, puis le surplus piétiné
static Verdict verifierRepartition(const Etat& etat, JoueurId joueur, const Action& action) {
    if (etat.etape != Etape::Bloqueurs) return refuser("repartition_hors_etape");
    if (!est_un_permanent_controle(etat, joueur, action.objet)) return refusDeLInstance("repartition_pas_a_vous", action.objet);

    for (const Attaque& attaque : etat.combat.attaques) {
        if (attaque.attaquant != action.objet) continue;
        const int bloqueurs = attaque.bloqueurs.size();
        if (bloqueurs == 0) return refusDeLInstance("repartition_pas_bloque", action.objet);
        if (static_cast<int>(action.choix.size()) != bloqueurs + 1) {
            Verdict verdict = refuser("repartition_nombre");
            verdict.parametres["attendu"] = bloqueurs + 1;
            return verdict;
        }

        int somme = 0;
        for (int quantite : action.choix) {
            if (quantite < 0) return refusDeLInstance("repartition_somme", action.objet);
            somme += quantite;
        }
        if (somme != force_courante(etat, action.objet)) {
            Verdict verdict = refusDeLInstance("repartition_somme", action.objet);
            verdict.parametres["force"] = force_courante(etat, action.objet);
            return verdict;
        }
        const int surplus = action.choix[bloqueurs];
        if (surplus > 0 && !a_un_mot_cle(etat, action.objet, "Trample")) return refusDeLInstance("repartition_pietinement", action.objet);
        if (surplus > 0) {
            for (int i = 0; i < bloqueurs; ++i) {
                if (action.choix[i] < degats_letaux(etat, action.objet, attaque.bloqueurs[i])) return refusDeLInstance("repartition_letal", action.objet);
            }
        }
        return Verdict();
    }
    return refusDeLInstance("repartition_pas_bloque", action.objet);
}

Verdict ArbitreBasique::valider(const Etat& etat, JoueurId joueur, const Action& action) const {
    const TypeAction type = action.type;

    if (!etat.joueurValide(joueur)) return refuser("joueur_inconnu");
    if (type == TypeAction::ChangerVie && !etat.joueurValide(action.cible)) return refuser("joueur_inconnu");
    if (utiliseUnObjet(type) && !etat.objetValide(action.objet)) return refuser("objet_inconnu");
    if (type == TypeAction::Deplacer && action.zone == Zone::Nombre) return refuser("zone_inconnue");

    if (etat.partieTerminee) return refuser("partie_terminee");

    if (estActionDebug(type) || (type == TypeAction::Degager && etat.modeBac)) {
        if (!etat.modeBac) return refuser("action_debug");
        return Verdict();
    }
    if (type == TypeAction::Abandonner) return Verdict();

    if (etat.miseEnPlace.active) {
        if (type == TypeAction::Mulligan || type == TypeAction::GarderMain) {
            if (etat.choix.actif) return refuser("choix_en_attente");
            if (joueur != etat.miseEnPlace.decideur) return refuser("pas_a_vous_de_decider");
            if (type == TypeAction::Mulligan && etat.miseEnPlace.mulligans[joueur] >= etat.miseEnPlace.mainInitiale - 1) return refuser("mulligan_impossible");
            return Verdict();
        }
        if (type != TypeAction::Choisir) return refuser("mise_en_place_en_cours");
    } else if (type == TypeAction::Mulligan || type == TypeAction::GarderMain) {
        return refuser("pas_de_mise_en_place");
    }

    if (type == TypeAction::Choisir) return verifierChoix(etat, joueur, action);
    if (etat.choix.actif) return refuser("choix_en_attente");
    if (type == TypeAction::DeclarerAttaquants || type == TypeAction::DeclarerBloqueurs) return verifierDeclaration(etat, joueur, action);
    if (etat.declaration != Declaration::Aucune) return refuser("declaration_en_attente");
    if (joueur != etat.joueurAttendu) return refuser("pas_la_priorite");

    if (type == TypeAction::RepartirDegats) return verifierRepartition(etat, joueur, action);

    if (type == TypeAction::Degager) {
        if (!est_un_terrain(etat, action.objet)) return refuser("action_debug");
        if (!est_un_permanent_controle(etat, joueur, action.objet)) return refuser("terrain_pas_en_jeu");
        if (!deja_engage(etat, action.objet)) return refuser("terrain_pas_engage");
        if (!peut_annuler_mana(etat, joueur, action.objet)) return refuser("mana_deja_depense");
        return Verdict();
    }

    if (type == TypeAction::JouerTerrain) {
        if (!phase_principale(etat)) return refuser("terrain_hors_phase");
        if (!etat.pile.empty()) return refuser("terrain_pile_non_vide");
        if (!dans_la_main(etat, joueur, action.objet)) return refuser("terrain_pas_en_main");
        if (!est_un_terrain(etat, action.objet)) return refuser("terrain_pas_un_terrain");
        if (terrains_joues(etat, joueur) >= 1) return refuser("terrain_deja_joue");
    }

    if (type == TypeAction::LancerSort) {
        if (!dans_la_main(etat, joueur, action.objet)) return refuser("sort_pas_en_main");
        if (est_un_terrain(etat, action.objet)) return refuser("sort_est_un_terrain");
        if (!peut_etre_lance_maintenant(etat, joueur, action.objet)) return refuser("sort_timing");

        const Carte& carte = *etat.objets[action.objet].carte;
        const int modes = nombreDeModes(carte);
        if (action.mode < 0 || (modes == 0 ? action.mode != 0 : action.mode >= modes)) return refuser("mode_invalide");

        const Verdict cibles = verifierCibles(etat, joueur, action.objet, lireExigences(carte, action.mode), action.cibles);
        if (cibles.refuse()) return cibles;
        return verifierPaiement(etat, joueur, cout_effectif(etat, joueur, action.objet), action);
    }

    if (type == TypeAction::ActiverCapacite) return verifierCapacite(etat, joueur, action);

    if (type == TypeAction::ActiverCapaciteMana) return verifierCapaciteDeMana(etat, joueur, action);
    if (type == TypeAction::Piloter) return verifierPilotage(etat, joueur, action);

    return Verdict();
}

}

namespace magic {

Zone ArbitreBasique::remplacerZone(const Etat& etat, ObjetId objet, Zone, Zone destination) const {
    if (destination != Zone::Cimetiere) return destination;
    for (ObjetId o : etat.exilerAuLieuDuCimetiere) {
        if (o == objet) return Zone::Exil;
    }
    return destination;
}

// effet d'un sort ou d'une capacité : cibles, script de la carte, effets simples lus dans le texte
void ArbitreBasique::resoudre(const Etat& etat, const ElementPile& element, Operation& operation) {
    const Carte& carte = *etat.objets[element.source].carte;
    const std::vector<Capacite> capacites = lireCapacites(carte);
    const bool sort = element.genre == GenreElement::Sort;
    const bool capaciteConnue = !sort && element.capacite >= 0 && element.capacite < static_cast<int>(capacites.size());

    if (element.capacite == kCapaciteEquipage) {
        EffetContinu effet;
        effet.source = element.source;
        effet.cible = element.source;
        effet.genre = GenreEffet::Type;
        effet.valeur = "Creature";
        effet.duree = DureeEffet::FinDuTour;
        operation.ajouterEffet(effet);
        return;
    }

    // toutes les cibles sont devenues illégales : sans effet (CR 608.2b)
    if (!element.cibles.empty()) {
        std::vector<Exigence> exigences;
        if (sort) exigences = lireExigences(carte, element.mode);
        else if (capaciteConnue) exigences = lireExigencesDeLEffet(capacites[element.capacite].effet);

        bool uneLegale = false;
        const int nombre = element.cibles.size();
        for (int i = 0; i < nombre; ++i) {
            if (i < static_cast<int>(exigences.size()) && cible_legale(etat, element.controleur, element.source, exigences[i], element.cibles[i])) uneLegale = true;
        }
        if (!uneLegale) {
            operation.noter("echec_cible", "echec_cible", {{"joueur", element.controleur}, {"objet", element.source}}, "arbitre");
            if (sort && carte.estPermanent()) operation.deplacer(element.controleur, element.source, Zone::Cimetiere, "au_cimetiere");
            return;
        }
    }

    const std::shared_ptr<ScriptCarte> script = Registre::trouver(carte);
    if (script) {
        script->resoudre(etat, element, operation);
        return;
    }
    if (sort && carte.estPermanent()) return;
    if (!sort && !capaciteConnue) return;

    const std::string brut = capaciteConnue ? capacites[element.capacite].effet : "";
    if (!sort && brut.substr(0, 9) == "Fabricate") {
        operation.demanderChoix(GenreChoix::Mode, element.controleur, std::vector<int>{0, 1}, 1, 1, element.source);
        operation.etat.choix.element = element;
        return;
    }
    if (!sort && brut.substr(0, 16) == "Attach to target") {
        operation.attacher(element.source, element.cibles[0].id);
        return;
    }

    if (!sort && capacites[element.capacite].facultative) {
        operation.demanderChoix(GenreChoix::OuiNon, element.controleur, std::vector<int>{0, 1}, 1, 1, element.source);
        operation.etat.choix.element = element;
        return;
    }
    const std::string effet = sort ? carte.texteOracle : capacites[element.capacite].effet;
    if (!effetGenerique(effet, element.controleur, element.source, operation)) operation.effetNonImplemente(element.source, element.controleur);
}

// capacités déclenchées par l'événement : elles attendent d'être mises sur la pile
static bool declencheurCorrespond(const Etat& etat, const Evenement& evenement, const Objet& objet, const std::string& declencheur) {
    const std::map<std::string, int>& p = evenement.parametres;
    const std::string& type = evenement.type;
    const bool enJeu = objet.zone == Zone::ChampDeBataille;
    const bool concerne = p.count("objet") > 0 && p.at("objet") == objet.id;

    if (declencheur == "entre") return type == "deplacer" && concerne && p.at("arrivee") == static_cast<int>(Zone::ChampDeBataille);
    if (declencheur == "meurt") {
        return type == "deplacer" && concerne && p.at("origine") == static_cast<int>(Zone::ChampDeBataille) && p.at("arrivee") == static_cast<int>(Zone::Cimetiere);
    }
    if (declencheur == "attaque") return type == "declarer_attaquant" && concerne;

    if (type == "debut_etape" && enJeu) {
        const bool tour = objet.controleur == etat.joueurActif;
        const int etape = p.at("etape");
        if (declencheur == "entretien_du_controleur") return etape == static_cast<int>(Etape::Entretien) && tour;
        if (declencheur == "entretien_de_chacun") return etape == static_cast<int>(Etape::Entretien);
        if (declencheur == "fin_du_controleur") return etape == static_cast<int>(Etape::Fin) && tour;
        if (declencheur == "fin_de_chacun") return etape == static_cast<int>(Etape::Fin);
    }
    if (declencheur == "lance_sort") return type == "lancer_sort" && enJeu && objet.controleur == p.at("joueur");
    return false;
}

static void chercherLesDeclencheurs(const Etat& etat, const Evenement& evenement, Operation& operation) {
    for (const Objet& objet : etat.objets) {
        const bool enJeu = objet.zone == Zone::ChampDeBataille;
        const bool concerne = evenement.parametres.count("objet") > 0 && evenement.parametres.at("objet") == objet.id;
        if (!enJeu && !concerne) continue;

        for (const Capacite& capacite : lireCapacites(*objet.carte)) {
            if (capacite.genre != GenreCapacite::Declenchee || !capacite.supportee) continue;
            if (declencheurCorrespond(etat, evenement, objet, capacite.declencheur)) operation.declencher(objet.id, capacite.indice, objet.controleur);
        }
    }
}

}

namespace magic {

struct DegatPrevu {
    ObjetId source = kAucunObjet;
    Cible cible;
    int montant = 0;
};

// dégâts d'un attaquant : bloqué ou non, piétinement, répartition choisie ou automatique
static void degatsDeLAttaquant(const Etat& etat, const Attaque& attaque, std::vector<DegatPrevu>& prevus) {
    const ObjetId a = attaque.attaquant;
    const int force = force_courante(etat, a);
    if (force <= 0) return;

    DegatPrevu vers;
    vers.source = a;
    vers.cible = attaque.cible;
    const bool cibleEnJeu = attaque.cible.joueur || etat.objets[attaque.cible.id].zone == Zone::ChampDeBataille;

    std::vector<ObjetId> vivants;
    std::vector<int> voulus;
    const int nombre = attaque.bloqueurs.size();
    for (int i = 0; i < nombre; ++i) {
        if (etat.objets[attaque.bloqueurs[i]].zone != Zone::ChampDeBataille) continue;
        vivants.push_back(attaque.bloqueurs[i]);
        if (!attaque.repartition.empty()) voulus.push_back(attaque.repartition[i]);
    }
    const bool pietine = a_un_mot_cle(etat, a, "Trample");

    if (nombre == 0 || (vivants.empty() && pietine)) {
        if (cibleEnJeu) {
            vers.montant = force;
            prevus.push_back(vers);
        }
        return;
    }

    int reste = force;
    const int nbVivants = vivants.size();
    for (int i = 0; i < nbVivants; ++i) {
        DegatPrevu sur;
        sur.source = a;
        sur.cible = Cible::deObjet(vivants[i]);
        if (!voulus.empty()) {
            sur.montant = voulus[i];
        } else {
            const int letal = degats_letaux(etat, a, vivants[i]);
            sur.montant = (i == nbVivants - 1 && !pietine) ? reste : (letal < reste ? letal : reste);
        }
        reste -= sur.montant;
        prevus.push_back(sur);
    }
    if (pietine && cibleEnJeu) {
        vers.montant = attaque.repartition.empty() ? reste : attaque.repartition[nombre];
        prevus.push_back(vers);
    }
}

static void degatsDeCombat(const Etat& etat, Etape etape, Operation& operation) {
    std::vector<DegatPrevu> prevus;
    for (const Attaque& attaque : etat.combat.attaques) {
        if (etat.objets[attaque.attaquant].zone == Zone::ChampDeBataille && inflige_des_degats_dans(etat, attaque.attaquant, etape)) {
            degatsDeLAttaquant(etat, attaque, prevus);
        }
        for (ObjetId bloqueur : attaque.bloqueurs) {
            if (etat.objets[bloqueur].zone != Zone::ChampDeBataille || !inflige_des_degats_dans(etat, bloqueur, etape)) continue;
            DegatPrevu retour;
            retour.source = bloqueur;
            retour.cible = Cible::deObjet(attaque.attaquant);
            retour.montant = force_courante(etat, bloqueur);
            prevus.push_back(retour);
        }
    }
    for (const DegatPrevu& degat : prevus) {
        if (degat.montant > 0) operation.infligerDegats(degat.source, degat.cible, degat.montant, true);
    }
}

void ArbitreBasique::reagir(const Etat& etat, const Evenement& evenement, Operation& operation) {
    chercherLesDeclencheurs(etat, evenement, operation);
    if (evenement.type == "deplacer" && evenement.parametres.at("arrivee") == static_cast<int>(Zone::ChampDeBataille)) {
        const ObjetId objet = evenement.parametres.at("objet");
        const Carte& carte = *etat.objets[objet].carte;
        const std::shared_ptr<ScriptCarte> script = Registre::trouver(carte);
        if (script) script->entreEnJeu(etat, objet, operation);

        if (a_le_type(etat, objet, "Planeswalker") && !carte.loyaute.empty()) operation.poserCompteur(objet, "loyaute", std::stoi(carte.loyaute), objet);
        if (a_le_type(etat, objet, "Aura") || a_le_type(etat, objet, "Equipment")) installerEffetsDAttachement(carte, objet, operation);
    }

    if (evenement.type == "declarer_attaquant") {
        const ObjetId objet = evenement.parametres.at("objet");
        if (!a_un_mot_cle(etat, objet, "Vigilance")) operation.engager(etat.objets[objet].controleur, objet, true);
    } else if (evenement.type == "debut_etape") {
        const Etape etape = static_cast<Etape>(evenement.parametres.at("etape"));
        if (etape == Etape::DegatsInitiative || etape == Etape::Degats) degatsDeCombat(etat, etape, operation);
    } else if (evenement.type == "choix_fait" && evenement.parametres.at("genre") == static_cast<int>(GenreChoix::OuiNon)) {
        const ElementPile& element = etat.choix.element;
        const std::vector<Capacite> capacites = lireCapacites(*etat.objets[element.source].carte);
        if (etat.dernierChoix[0] == 1 && !effetGenerique(capacites[element.capacite].effet, element.controleur, element.source, operation)) {
            operation.effetNonImplemente(element.source, element.controleur);
        }
    } else if (evenement.type == "choix_fait" && evenement.parametres.at("genre") == static_cast<int>(GenreChoix::Mode)) {
        const ElementPile& element = etat.choix.element;
        const std::vector<Capacite> capacites = lireCapacites(*etat.objets[element.source].carte);
        const int nombre = std::stoi(capacites[element.capacite].effet.substr(10));  // « Fabricate 2. »
        if (etat.dernierChoix[0] == 0) {
            if (etat.objets[element.source].zone == Zone::ChampDeBataille) operation.poserCompteur(element.source, "+1/+1", nombre, element.source);
        } else {
            for (int i = 0; i < nombre; ++i) operation.creerJeton(element.controleur, "Servo", element.source);
        }
    } else if (evenement.type == "choix_fait" && evenement.parametres.at("genre") == static_cast<int>(GenreChoix::Legende)) {
        const ObjetId gardee = etat.dernierChoix[0];
        for (int copie : etat.choix.options) {
            if (copie != gardee) operation.deplacer(etat.objets[copie].proprietaire, copie, Zone::Cimetiere, "regle_des_legendes");
        }
    } else if (evenement.type == "degats") {
        const ObjetId source = evenement.parametres.at("objet");
        const int montant = evenement.parametres.at("montant");
        if (montant > 0 && a_un_mot_cle(etat, source, "Lifelink")) {
            operation.changerVie(etat.objets[source].controleur, montant, "lien_de_vie", source);
        }
    }
}

}

namespace magic {

struct Sanction {
    ObjetId objet = kAucunObjet;
    std::string regle;
    int cause = -1;
};

// dernier événement du type voulu dont le paramètre `cle` vaut `valeur` ; -1 s'il n'y en a pas
static int dernierEvenement(const std::vector<Evenement>& journal, const std::string& type, const std::string& cle, int valeur) {
    for (int i = static_cast<int>(journal.size()) - 1; i >= 0; --i) {
        if (journal[i].type == type && journal[i].parametres.count(cle) > 0 && journal[i].parametres.at(cle) == valeur) return i;
    }
    return -1;
}

static bool aRecuUnContactMortel(const Etat& etat, ObjetId objet) {
    for (ObjetId source : etat.objets[objet].sourcesDeDegats) {
        if (a_un_mot_cle(etat, source, "Deathtouch")) return true;
    }
    return false;
}

// permanents à mettre au cimetière à cause des actions basées sur l'état
static void permanentsMorts(const Etat& etat, const std::vector<Evenement>& journal, std::vector<Sanction>& morts) {
    for (const Objet& objet : etat.objets) {
        if (objet.zone != Zone::ChampDeBataille) continue;
        Sanction sanction;
        sanction.objet = objet.id;
        sanction.cause = dernierEvenement(journal, "degats", "cible", objet.id);

        if (a_le_type(etat, objet.id, "Creature")) {
            const int endurance = endurance_courante(etat, objet.id);
            const bool indestructible = a_un_mot_cle(etat, objet.id, "Indestructible");
            if (endurance <= 0) sanction.regle = "mort_endurance_nulle";
            else if (!indestructible && objet.degats >= endurance) sanction.regle = "mort_degats_letaux";
            else if (!indestructible && objet.degats > 0 && aRecuUnContactMortel(etat, objet.id)) sanction.regle = "mort_contact_mortel";
        }
        if (sanction.regle.empty() && objet.compteurs.count("loyaute") > 0 && objet.compteurs.at("loyaute") <= 0 && a_le_type(etat, objet.id, "Planeswalker")) {
            sanction.regle = "mort_loyaute_nulle";
        }
        if (!sanction.regle.empty()) morts.push_back(sanction);
    }
}

// deux légendes de même nom sous le même contrôle : le joueur en garde une (CR 704.5j)
static bool demanderLaRegleDesLegendes(const Etat& etat, Operation& operation) {
    for (const Objet& a : etat.objets) {
        if (a.zone != Zone::ChampDeBataille || !a_le_type(etat, a.id, "Legendary")) continue;
        std::vector<int> copies;
        for (const Objet& b : etat.objets) {
            if (b.zone == Zone::ChampDeBataille && b.controleur == a.controleur && b.carte->nom == a.carte->nom) copies.push_back(b.id);
        }
        if (copies.size() < 2) continue;
        operation.demanderChoix(GenreChoix::Legende, a.controleur, copies, 1, 1, kAucunObjet);
        return true;
    }
    return false;
}

// jetons hors du champ de bataille, auras sans objet, équipements mal attachés, compteurs +1/+1 et -1/-1
static bool nettoyerLesObjets(const Etat& etat, Operation& operation) {
    bool change = false;
    for (const Objet& objet : etat.objets) {
        if (objet.jeton && objet.zone != Zone::ChampDeBataille && objet.zone != Zone::Disparu) {
            operation.deplacer(objet.proprietaire, objet.id, Zone::Disparu, "jeton_disparait");
            change = true;
            continue;
        }
        if (objet.zone != Zone::ChampDeBataille) continue;

        const bool attacheEnJeu = objet.attacheA != kAucunObjet && etat.objets[objet.attacheA].zone == Zone::ChampDeBataille;
        if (a_le_type(etat, objet.id, "Aura") && !attacheEnJeu) {
            operation.deplacer(objet.proprietaire, objet.id, Zone::Cimetiere, "aura_orpheline");
            change = true;
        } else if (a_le_type(etat, objet.id, "Equipment") && objet.attacheA != kAucunObjet &&
                   (!attacheEnJeu || !a_le_type(etat, objet.attacheA, "Creature"))) {
            operation.detacher(objet.id);
            change = true;
        }

        const int plus = nb_compteurs(etat, objet.id, "+1/+1");
        const int moins = nb_compteurs(etat, objet.id, "-1/-1");
        if (plus > 0 && moins > 0) {
            const int retires = plus < moins ? plus : moins;
            operation.poserCompteur(objet.id, "+1/+1", -retires, objet.id);
            operation.poserCompteur(objet.id, "-1/-1", -retires, objet.id);
            change = true;
        }
    }
    return change;
}

bool ArbitreBasique::verifierEtat(const Etat& etat, Operation& operation) {
    if (etat.partieTerminee || etat.choix.actif) return false;
    const std::vector<Evenement>& journal = operation.journal.evenements;
    bool change = false;

    std::vector<JoueurId> perdants;
    std::vector<std::string> motifs;
    std::vector<int> causes;
    for (JoueurId id = 0; id < etat.nbJoueurs(); ++id) {
        const Joueur& joueur = etat.joueurs[id];
        if (joueur.statut != StatutJoueur::EnJeu) continue;
        if (joueur.vie <= 0) {
            perdants.push_back(id);
            motifs.push_back("perte_vie");
            const int degats = dernierEvenement(journal, "degats", "cible", id);
            const int vie = dernierEvenement(journal, "changer_vie", "cible", id);
            causes.push_back(degats > vie ? degats : vie);
        } else if (joueur.aPiocheAVide) {
            perdants.push_back(id);
            motifs.push_back("perte_pioche");
            causes.push_back(dernierEvenement(journal, "pioche_vide", "joueur", id));
        }
    }
    const int nbPerdants = perdants.size();
    for (int i = 0; i < nbPerdants; ++i) {
        operation.cause = causes[i];
        operation.perdre(perdants[i], motifs[i]);
        change = true;
    }

    std::vector<Sanction> morts;
    permanentsMorts(etat, journal, morts);
    for (const Sanction& mort : morts) {
        operation.cause = mort.cause;
        operation.deplacer(etat.objets[mort.objet].proprietaire, mort.objet, Zone::Cimetiere, mort.regle);
        change = true;
    }
    if (nettoyerLesObjets(etat, operation)) change = true;
    operation.cause = -1;
    if (change) return true;

    if (demanderLaRegleDesLegendes(etat, operation)) return true;

    int restants = 0;
    JoueurId dernier = -1;
    for (JoueurId id = 0; id < etat.nbJoueurs(); ++id) {
        if (etat.joueurs[id].statut == StatutJoueur::EnJeu) {
            ++restants;
            dernier = id;
        }
    }
    if (restants <= 1) {
        operation.terminerPartie(restants == 1 ? dernier : -1);
        return true;
    }
    return false;
}

}
