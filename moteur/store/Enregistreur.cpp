#include "store/Enregistreur.hpp"

#include <iostream>
#include <set>

#include "codes/GenresDeTrace.hpp"
#include "store/TraceActive.hpp"

static const std::string marqueAppel = "Call constraint: ";
static const std::string marqueSortie = "Exit constraint: ";

// a#12(3) → a(3)
static std::string sansNumeros(const std::string& faits) {
    std::string texte;
    bool numero = false;
    for (char c : faits) {
        if (c == '#') {
            numero = true;
        } else if (numero && c >= '0' && c <= '9') {
            continue;
        } else {
            numero = false;
            if (c != '\n') {
                texte += c;
            }
        }
    }
    return texte;
}

// « … a#12(3) » → "12" : premier fait de la ligne
static std::string numeroDuFait(const std::string& texte) {
    const size_t diese = texte.find('#');
    return diese == std::string::npos ? "" : texte.substr(diese + 1, texte.find('(', diese) - diese - 1);
}

static std::string nomDuFait(const std::string& fait) {
    return fait.substr(0, fait.find('('));
}

Enregistreur::Enregistreur(const Journal& journal, std::vector<LigneDeTrace>& lignes)
    : journal_(journal), lignes_(lignes), sortie_(this), premierEvenement_(journal.evenements.size()) {
    chr::Log::set_output(sortie_);
    chr::Log::register_flags(chr::Log::CALL | chr::Log::EXIT | chr::Log::COMMIT | chr::Log::INSERT | chr::Log::REMOVE);
    traceActive = true;
}

Enregistreur::~Enregistreur() {
    traceActive = false;
    chr::Log::unregister_flags(chr::Log::ALL);
    chr::Log::set_output(std::cerr);
    relier();
    rattacher();
}

int Enregistreur::sync() {
    const std::string texte = str();
    str("");
    Recue recue;
    recue.numero = numeroDuFait(texte);
    recue.evenements = journal_.evenements.size();
    const size_t appel = texte.find(marqueAppel);
    recue.appel = appel != std::string::npos;
    recue.sortie = texte.find(marqueSortie) != std::string::npos;
    if (recue.appel) {
        recue.ligne = LigneDeTrace{0, trace_fait_du_joueur, "", sansNumeros(texte.substr(appel + marqueAppel.size()))};
    }
    if (recue.appel || recue.sortie || lireTrace(texte, recue.ligne)) {
        recues_.push_back(recue);
    }
    return 0;
}

// quelle règle a produit chaque ligne et chaque événement
void Enregistreur::relier() {
    std::set<std::string> sortis;
    for (const Recue& recue : recues_) {
        if (recue.sortie) {
            sortis.insert(recue.numero);
        }
    }
    for (const Recue& recue : recues_) {
        emettrices_.resize(recue.evenements - premierEvenement_, regleCourante());      // ajoutés par la règle en cours
        if (recue.appel) {
            if (pile_.empty()) {
                ajouterLigne(recue.ligne, -1);
            }
            // a(N) <=> …, a(N - 1) : chrppc en fait une boucle, a(N - 1) remplace a(N), qui ne signale pas sa sortie
            const bool boucle = !pile_.empty() && pile_.back().nom == nomDuFait(recue.ligne.faits) && sortis.count(pile_.back().numero) == 0;
            const int appelante = regleCourante();
            if (boucle) {
                pile_.pop_back();
            }
            pile_.push_back(Appel{nomDuFait(recue.ligne.faits), recue.numero, appelante, appelante});
        } else if (recue.sortie) {
            while (!pile_.empty() && pile_.back().numero != recue.numero) {
                pile_.pop_back();
            }
            if (!pile_.empty()) {
                pile_.pop_back();
            }
        } else if (recue.ligne.genre == trace_regle) {
            ajouterLigne(recue.ligne, pile_.empty() ? -1 : pile_.back().appelante);
            if (!pile_.empty()) {
                pile_.back().courante = lignes_.size() - 1;
            }
        } else {
            // CHR++ ne range le fait actif qu'à sa première règle : il vient pourtant de la règle qui l'a créé
            const bool faitActif = recue.ligne.genre == trace_fait_ajoute && !pile_.empty() && pile_.back().numero == recue.numero;
            ajouterLigne(recue.ligne, faitActif ? pile_.back().appelante : regleCourante());
        }
    }
    emettrices_.resize(journal_.evenements.size() - premierEvenement_, regleCourante());
}

int Enregistreur::regleCourante() const {
    return pile_.empty() ? -1 : pile_.back().courante;
}

void Enregistreur::ajouterLigne(const LigneDeTrace& ligne, int parente) {
    lignes_.push_back(ligne);
    parentes_.push_back(parente);
}

// événement d'une règle : celui qu'elle ajoute, sinon le premier ajouté par ses conséquences, sinon celui de la règle qui l'a provoquée
void Enregistreur::rattacher() {
    std::vector<int> ajoute(lignes_.size(), -1);
    std::vector<int> consequence(lignes_.size(), -1);
    for (int i = 0; i < emettrices_.size(); i++) {
        const int evenement = premierEvenement_ + i;
        if (emettrices_[i] >= 0 && ajoute[emettrices_[i]] < 0) {
            ajoute[emettrices_[i]] = evenement;
        }
        for (int regle = emettrices_[i]; regle >= 0 && consequence[regle] < 0; regle = parentes_[regle]) {
            consequence[regle] = evenement;
        }
    }
    for (int i = 0; i < lignes_.size(); i++) {      // une règle est avant ce qu'elle produit
        if (ajoute[i] >= 0) {
            lignes_[i].evenement = ajoute[i];
        } else if (consequence[i] >= 0) {
            lignes_[i].evenement = consequence[i];
        } else {
            lignes_[i].evenement = parentes_[i] >= 0 ? lignes_[parentes_[i]].evenement : premierEvenement_;
        }
    }
}

bool lireTrace(const std::string& texte, LigneDeTrace& ligne) {
    const std::string marques[] = {"Commit rule with: ", "New constraint inserted: ", "Remove constraint: "};
    const int genres[] = {trace_regle, trace_fait_ajoute, trace_fait_retire};
    for (int i = 0; i < 3; i++) {
        size_t position = texte.find(marques[i]);
        if (position == std::string::npos) {
            continue;
        }
        ligne.genre = genres[i];
        ligne.faits = sansNumeros(texte.substr(position + marques[i].size()));
        if (ligne.genre == trace_regle) {
            size_t fin = texte.rfind(']', position);
            size_t debut = texte.rfind('[', fin);
            ligne.regle = texte.substr(debut + 1, fin - debut - 1);
        }
        return true;
    }
    return false;
}
