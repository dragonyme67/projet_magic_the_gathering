#include "magic/ArbitreChr.hpp"

#include "Tools.hpp"
#include "ReglesARBITRE.hh"
#include "ReglesREACTIONS.hh"
#include "ReglesEFFETS.hh"
#include "ReglesSUITES.hh"

namespace magic
{

    Verdict ArbitreChr::valider(const Etat &etat, JoueurId joueur, const Action &action) const
    {
        ::Verdict resultat;  // le Verdict de Tools.hpp (paramètre du store ARBITRE), pas magic::Verdict
        chr::Shared_obj<ARBITRE> magasin = ARBITRE::create(etat, resultat);
        magasin->demande(static_cast<int>(joueur), static_cast<int>(action.type), action.objet, static_cast<int>(action.mana));
        if (!resultat.regle.empty())
        {
            Verdict verdict;
            verdict.regle = resultat.regle;
            return verdict;
        }
        return base_.valider(etat, joueur, action);
    }

    Zone ArbitreChr::remplacerZone(const Etat &etat, ObjetId objet, Zone origine, Zone destination) const
    {
        return base_.remplacerZone(etat, objet, origine, destination);
    }

    bool ArbitreChr::verifierEtat(const Etat &etat, Operation &operation)
    {
        return base_.verifierEtat(etat, operation);
    }

    void ArbitreChr::reagir(const Etat &etat, const Evenement &evenement, Operation &operation)
    {
        if (evenement.type == "choix_fait" && evenement.parametres.at("genre") == static_cast<int>(GenreChoix::Cible))
        {
            const ElementPile &element = etat.choix.element;
            bool traite = true;
            chr::Shared_obj<SUITES> magasin = SUITES::create(operation, traite);
            magasin->cible_choisie(element.source, element.controleur, element.capacite, etat.dernierChoix[0], etat.objets[element.source].carte->nom);
            if (traite)
                return;
        }
        if (evenement.type == "choix_fait" && evenement.parametres.at("genre") == static_cast<int>(GenreChoix::OuiNon))
        {
            const ElementPile &element = etat.choix.element;
            bool traite = true;
            chr::Shared_obj<SUITES> magasin = SUITES::create(operation, traite);
            magasin->reponse(element.source, element.controleur, element.capacite, etat.dernierChoix[0], etat.objets[element.source].carte->nom);
            if (traite)
                return;
        }
        const int genre = genre_evt(evenement);
        if (genre != kEvtAucun)
        {
            chr::Shared_obj<REACTIONS> magasin = REACTIONS::create(operation);
            for (const Objet &objet : etat.objets)
            {
                if (objet.zone == Zone::ChampDeBataille)
                    magasin->carte(objet.id, objet.controleur, objet.carte->nom);
            }
            if (genre == kEvtMeurt)
            {
                const Objet &mort = etat.objets[objet_evt(evenement)];
                magasin->carte(mort.id, mort.controleur, mort.carte->nom);
            }
            magasin->evt(genre, joueur_evt(etat, evenement), objet_evt(evenement));
        }
        base_.reagir(etat, evenement, operation);
    }

    void ArbitreChr::resoudre(const Etat &etat, const ElementPile &element, Operation &operation)
    {
        bool traite = true;
        chr::Shared_obj<EFFETS> magasin = EFFETS::create(operation, traite);
        if (!element.cibles.empty() && !element.cibles[0].joueur)
            magasin->cible(element.cibles[0].id);
        magasin->resolution(element.source, element.controleur, element.capacite, etat.objets[element.source].carte->nom);
        if (!traite)
            base_.resoudre(etat, element, operation);
    }

}