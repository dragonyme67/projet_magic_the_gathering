#include "store/Projection.hpp"

#include "ReglesREGLES.hh"

void projeterPartie(const Etat& etat, REGLES& store) {
    store.tour(etat.tour);
    store.joueur_actif(etat.joueurActif);
    store.etape(etat.etape);
    store.attente(etat.joueurAttendu, etat.decisionAttendue);
    store.passes(etat.passesDePriorite);
    if (etat.partieTerminee) {
        store.partie_terminee();
    }
    if (etat.vainqueur >= 0) {
        store.vainqueur(etat.vainqueur);
    }
}

void projeterJoueur(const Etat& etat, int joueur, REGLES& store) {
    store.vie(joueur, etat.joueurs[joueur].vie);
    store.energie(joueur, etat.joueurs[joueur].energie);
    store.terrains_joues(joueur, etat.joueurs[joueur].terrainsJoues);
    store.sorts_lances(joueur, etat.joueurs[joueur].sortsLances);
    if (etat.joueurs[joueur].marqueurPose) {
        store.marqueur_pose(joueur);
    }
    for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) {
        store.mana(joueur, couleur, etat.joueurs[joueur].mana[couleur]);
    }
    if (etat.joueurs[joueur].aPiocheDansUneBibliothequeVide) {
        store.a_pioche_dans_le_vide(joueur);
    }
    if (etat.joueurs[joueur].aPerdu) {
        store.a_perdu(joueur);
    }
}

void projeterObjet(const Objet& objet, REGLES& store) {
    store.objet(objet.id, objet.controleur, objet.zone);
    store.proprietaire(objet.id, objet.proprietaire);
    store.position(objet.id, objet.position);
    if (objet.engage) {
        store.engage(objet.id);
    }
    if (objet.arriveAuTour > 0) {
        store.arrive_au_tour(objet.id, objet.arriveAuTour);
    }
    if (objet.degatsMarques > 0) {
        store.degats_marques(objet.id, objet.degatsMarques);
    }
    if (objet.blesseParContactMortel) {
        store.blesse_par_contact_mortel(objet.id);
    }
    for (const Compteur& compteur : objet.compteurs) {
        store.compteur(objet.id, compteur.force, compteur.endurance, compteur.nombre);
    }
    if (objet.jeton >= 0) {
        store.jeton(objet.id, objet.jeton);
    }
    if (objet.attacheA >= 0) {
        store.attache_a(objet.id, objet.attacheA);
    }
    if (objet.exileePar >= 0) {
        store.exilee_par(objet.id, objet.exileePar, objet.lienDExil);
    }
    if (objet.jouablePar >= 0) {
        store.jouable(objet.id, objet.jouablePar, objet.dureeJouable, objet.payeeAvecToutMana ? 1 : 0);
    }
    if (objet.exileeApresResolution) {
        store.exilee_apres_resolution(objet.id);
    }
    if (objet.loyaute != 0 || (objet.zone == zone_champ_de_bataille && objet.carte->loyaute > 0)) {
        store.loyaute(objet.id, objet.loyaute);
    }
    if (objet.loyauteActiveeAuTour > 0) {
        store.loyaute_activee_au_tour(objet.id, objet.loyauteActiveeAuTour);
    }
}

int valeurDeMana(const Cout& cout) {
    int total = cout.generique;
    for (int n : cout.couleurs) {
        total += n;
    }
    return total;
}

void projeterCriteres(int objet, int capacite, int rang, const ExigenceDeCible& exigence, REGLES& store) {
    if (exigence.objet) store.exigence_objet(objet, capacite, rang);
    if (exigence.joueur) store.exigence_joueur(objet, capacite, rang);
    for (int type : exigence.types) store.exigence_type(objet, capacite, rang, type);
    if (exigence.controleur != controle_tous) store.exigence_controleur(objet, capacite, rang, exigence.controleur);
    if (exigence.attaquant) store.exigence_attaquant(objet, capacite, rang);
    if (exigence.attaquantOuBloqueur) store.exigence_attaquant_ou_bloqueur(objet, capacite, rang);
    if (exigence.engage) store.exigence_engage(objet, capacite, rang);
    if (exigence.motCle >= 0) store.exigence_mot_cle(objet, capacite, rang, exigence.motCle);
    if (exigence.forceMinimum >= 0) store.exigence_force_min(objet, capacite, rang, exigence.forceMinimum);
    if (exigence.valeurDeManaMaximum >= 0) store.exigence_valeur_max(objet, capacite, rang, exigence.valeurDeManaMaximum);
    if (exigence.autreQueLaSource) store.exigence_autre(objet, capacite, rang);
    for (const Critere& critere : exigence.criteres) store.critere(objet, capacite, rang, critere.genre, critere.valeur);
}

void projeterExigences(int objet, int capacite, const std::vector<ExigenceDeCible>& exigences, REGLES& store) {
    for (int rang = 0; rang < exigences.size(); rang++) {
        if (exigences[rang].enNombreVariable()) {
            store.exigence_libre(objet, capacite, rang, exigences[rang].minimum, exigences[rang].maximum);
        } else {
            store.exigence(objet, capacite, rang);
        }
        projeterCriteres(objet, capacite, rang, exigences[rang], store);
    }
}

void projeterCouts(int objet, int capacite, const std::vector<CoutAChoisir>& couts, REGLES& store) {
    for (const CoutAChoisir& cout : couts) {
        store.cout_a_choisir(objet, capacite, cout.genre, cout.nombre);
        projeterCriteres(objet, capacite, rang_de_cout, cout.filtre, store);
    }
}

void projeterCarte(const Objet& objet, REGLES& store) {
    const Carte& carte = *objet.carte;
    for (int type : carte.types) {
        store.type(objet.id, type);
    }
    store.stats_imprimees(objet.id, carte.force, carte.endurance);
    if (carte.loyaute > 0) store.loyaute_imprimee(objet.id, carte.loyaute);
    for (int couleur = 0; couleur < nombre_de_couleurs; couleur++) {
        if (carte.cout.couleurs[couleur] > 0) {
            store.cout(objet.id, couleur, carte.cout.couleurs[couleur]);
        }
    }
    store.cout_generique(objet.id, carte.cout.generique);
    store.cout_x(objet.id, carte.cout.x);
    store.valeur_de_mana(objet.id, valeurDeMana(carte.cout));
    projeterCouts(objet.id, -1, carte.coutsAChoisir, store);
    projeterExigences(objet.id, -1, carte.cibles, store);
    projeterEffets(objet.id, -1, carte.effets, store);
    if (!carte.modes.empty()) store.modes(objet.id, carte.modes.size());
    for (int mode = 0; mode < carte.modes.size(); mode++) {
        projeterExigences(objet.id, -2 - mode, carte.modes[mode].cibles, store);
        projeterEffets(objet.id, -2 - mode, carte.modes[mode].effets, store);
    }
    store.carte(objet.id, carte.numero);
    for (int motCle : carte.motsCles) {
        store.mot_cle_imprime(objet.id, motCle);
    }
    for (int numero = 0; numero < carte.capacites.size(); numero++) {
        carte.capacites[numero]->projeter(objet.id, numero, store);
    }
}

void projeterPile(const Etat& etat, REGLES& store) {
    for (int position = 0; position < etat.pile.size(); position++) {
        const ElementPile& element = etat.pile[position];
        store.element_pile(element.id, position, element.genre, element.source, element.controleur, element.capacite, element.x, element.mode);
        for (int rang = 0; rang < element.cibles.size(); rang++) {
            if (element.cibles[rang].id >= 0) store.cible_element(element.id, rang, element.cibles[rang].joueur ? 1 : 0, element.cibles[rang].id);
        }
        for (const Retenu& retenu : element.retenus) store.retenu(element.id, retenu.objet, retenu.role);
        if (element.nombreRetenu != 0) store.nombre_retenu(element.id, element.nombreRetenu);
    }
}

void projeterJetons(const Etat& etat, REGLES& store) {
    store.prochain_objet(etat.objets.size());
    for (int modele = 0; modele < etat.jetons.size(); modele++) {
        const Carte& carte = *etat.jetons[modele];
        for (int type : carte.types) store.modele_type(modele, type);
        store.modele_stats(modele, carte.force, carte.endurance);
        for (int motCle : carte.motsCles) store.modele_mot_cle(modele, motCle);
    }
}

void projeterChoix(const ChoixEnAttente& choix, REGLES& store) {
    if (choix.joueur < 0) {
        return;
    }
    store.choix_en_attente(choix.joueur, choix.genre, choix.source, choix.capacite, choix.min, choix.max);
    for (int rang = 0; rang < choix.options.size(); rang++) {
        store.option(rang, choix.options[rang]);
    }
    if (choix.element >= 0) {
        store.choix_reprise(choix.element, choix.rangDEffet);
    }
}

void projeterEffetsContinus(const Etat& etat, REGLES& store) {
    for (const EffetContinu& effet : etat.effets) {
        if (effet.genre == effet_bonus) {
            store.bonus(effet.objet, effet.force, effet.endurance, effet.duree, effet.source);
        } else if (effet.genre == effet_devenir_creature) {
            store.effet_type(effet.objet, effet.type, effet.duree, effet.source);
        } else if (effet.genre == effet_prendre_controle) {
            store.controle_a_rendre(effet.objet, effet.joueur, effet.duree);
        } else if (effet.genre == effet_prevenir_source) {
            store.prevention_source(effet.joueur, effet.source, effet.duree);
        } else if (effet.genre == effet_exiler) {
            store.exil_a_la_fin(effet.objet);
        } else if (effet.genre == effet_prevenir_combat) {
            store.prevention_combat(effet.duree, effet.source);
        } else {
            store.effet_mot_cle(effet.objet, effet.motCle, effet.duree, effet.source);
        }
    }
}

void projeterEffets(int objet, int capacite, const std::vector<Effet>& effets, REGLES& store) {
    for (int rang = 0; rang < effets.size(); rang++) {
        const Effet& effet = effets[rang];
        store.effet(objet, capacite, rang, effet.genre, effet.quantite, effet.sujet, effet.cible, effet.force, effet.endurance, effet.valeur);
        if (effet.facultatif) store.effet_facultatif(objet, capacite, rang);
        if (effet.siFait) store.effet_si_fait(objet, capacite, rang);
        if (effet.sinon) store.effet_sinon(objet, capacite, rang);
        if (effet.decideur != sujet_controleur) store.effet_decideur(objet, capacite, rang, effet.decideur);
        if (effet.condition != condition_toujours) store.effet_condition(objet, capacite, rang, effet.condition, effet.nombreDeCondition);
        if (effet.quantiteDe != quantite_fixe) store.effet_quantite(objet, capacite, rang, effet.quantiteDe);
        if (effet.duree != duree_fin_du_tour) store.effet_duree(objet, capacite, rang, effet.duree);
        for (const ExigenceDeCible& filtre : effet.filtre) projeterCriteres(objet, capacite, rang_de_filtre + rang, filtre, store);
    }
}

void projeterCombat(const Etat& etat, REGLES& store) {
    for (const Attaque& attaque : etat.combat) {
        store.attaque(attaque.attaquant, attaque.joueur);
        if (attaque.planeswalker >= 0) store.attaque_planeswalker(attaque.attaquant, attaque.planeswalker);
        for (int bloqueur : attaque.bloqueurs) {
            store.bloque(bloqueur, attaque.attaquant);
        }
        for (const std::pair<const int, int>& part : attaque.repartition) {
            store.repartition(attaque.attaquant, part.first, part.second);
        }
    }
}

void projeter(const Etat& etat, REGLES& store) {
    projeterPartie(etat, store);
    for (int joueur = 0; joueur < etat.joueurs.size(); joueur++) {
        projeterJoueur(etat, joueur, store);
    }
    for (const Objet& objet : etat.objets) {
        projeterObjet(objet, store);
        projeterCarte(objet, store);
    }
    projeterPile(etat, store);
    projeterCombat(etat, store);
    projeterEffetsContinus(etat, store);
    projeterChoix(etat.choix, store);
    projeterJetons(etat, store);
    for (const DeclencheurEnAttente& declencheur : etat.declencheurs) {
        store.declencheur_en_attente(declencheur.source, declencheur.capacite, declencheur.controleur, declencheur.cause);
    }
    for (const Objet& objet : etat.objets) {
        store.deduire(objet.id);
    }
}
