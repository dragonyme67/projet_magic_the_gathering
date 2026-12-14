import { useState } from "react"

import type { Partie } from "../interfaces/Partie"
import formaterDescription from "../utils/formaterDescription"
import ChoixDecksComponent from "./ChoixDecksComponent"

const ETAPES: Record<string, string> = {
  entretien: 'Entretien',
  pioche: 'Pioche',
  principale1: 'Phase principale 1',
  debut_combat: 'Début du combat',
  attaquants: 'Attaquants',
  bloqueurs: 'Bloqueurs',
  degats_initiative: 'Dégâts (initiative)',
  degats: 'Dégâts de combat',
  fin_combat: 'Fin du combat',
  principale2: 'Phase principale 2',
  fin: 'Fin du tour',
  nettoyage: 'Nettoyage',
}

interface InfoPartieProps {
  partie: Partie
  voirAdverse: boolean
  onVoirAdverse: (valeur: boolean) => void
  pauseSurLaPile: boolean
  onPauseSurLaPile: (valeur: boolean) => void
  onPasser: () => void
  onAbandonner: () => void
  onNouvelle: (parametres: string) => void
}

const bouton = 'rounded-full border border-[#d8c27c]/60 bg-[#2a4d3f]/80 px-3 py-1 text-sm font-bold text-[#e4d194] hover:bg-[#41705b] disabled:opacity-40'

function InfoPartieComponent({ partie, voirAdverse, onVoirAdverse, pauseSurLaPile, onPauseSurLaPile, onPasser, onAbandonner, onNouvelle }: InfoPartieProps) {
  const actif = partie.joueurs[partie.joueurActif]
  const [choixDecks, setChoixDecks] = useState(false)

  function lancer(decks: string[]) {
    setChoixDecks(false)
    onNouvelle('?' + decks.map((id, i) => `deck${i + 1}=${encodeURIComponent(id)}`).join('&'))
  }

  const SYMBOLES = ['W', 'U', 'B', 'R', 'G', 'C']
  const COULEURS: Record<string, string> = { 
    W: '#f3ecc8', U: '#7db3e6', B: '#8a7f8c', R: '#e87c63', G: '#7bc27f', C: '#d9d9d9' 
  }

  function carteJoueur(index: number) {
    const joueur = partie.joueurs[index]
    if (!joueur) return null

    const estActif = index === partie.joueurActif

    return (
      <div 
        className={`flex flex-col gap-2 rounded-xl border p-3 transition-all duration-300 ${
          estActif 
            ? 'border-[#d8c27c] bg-[#2a4d3f]/70 shadow-[0_0_12px_rgba(216,194,124,0.35)] ring-1 ring-[#d8c27c]/50' 
            : 'border-[#cfe0d0]/25 bg-[#2a4d3f]/40'
        }`}
      >
        {/* Informations du joueur */}
        <div className="flex items-center justify-between font-bold">
          <span className={estActif ? 'text-[#e4d194]' : ''}>
            {joueur.nom}{estActif ? ' ▶' : ''}
          </span>
          <span>
            {joueur.vie} PV
            {joueur.energie > 0 && <span> · {joueur.energie}{formaterDescription('{E}')}</span>}
          </span>
        </div>

        {/* Réserve de mana */}
        <div className="flex flex-wrap items-center gap-1.5 text-xs pt-1 border-t border-white/10">
          {SYMBOLES.map((s) => (joueur.reserve[s] ?? 0) > 0 && (
            <span
              key={s}
              className="flex items-center gap-1 rounded-full px-2 py-0.5 font-bold text-[#10241c]"
              style={{ backgroundColor: COULEURS[s] }}
            >
              <span>{joueur.reserve[s]}</span>
              <span>{formaterDescription(`{${s}}`)}</span>
            </span>
          ))}
          {SYMBOLES.every((s) => (joueur.reserve[s] ?? 0) === 0) && (
            <span className="opacity-50 text-xs italic">Pas de mana</span>
          )}
        </div>
      </div>
    )
  }

  return (
    <div className="flex min-h-0 flex-1 flex-col justify-between gap-2 overflow-y-auto p-2 text-sm">
      {/* Joueur du haut */}
      <div>
        {carteJoueur(0)}
      </div>

      {/* Affichage de l'état de la partie + Options */}
      <div className="my-auto flex flex-col gap-2">
        <div className="rounded-xl border border-[#d8c27c]/45 bg-[#2a4d3f]/60 p-2 text-center">
          <div className="font-titre italic">Tour {partie.tour}</div>
          <div className="font-titre text-lg font-bold text-[#e4d194]">{actif.nom} joue</div>
          <div>{ETAPES[partie.etape] ?? partie.etape}</div>
        </div>
        {partie.preventionCombat !== null && (
          <div className="rounded-xl border border-[#9fc3e7]/60 bg-[#4a6fa5]/40 p-2 text-center text-xs">
            Ce tour, les dégâts de combat aux joueurs sont prévenus{partie.preventionCombat ? ` (${partie.preventionCombat})` : ''}.
          </div>
        )}

        <details className="rounded-xl border border-[#cfe0d0]/25 bg-[#2a4d3f]/40 p-2">
          <summary className="cursor-pointer font-bold">Options</summary>
          <div className="mt-2 flex flex-col gap-2">
            <label className="flex items-center gap-2">
              <input type="checkbox" checked={voirAdverse} onChange={(e) => onVoirAdverse(e.target.checked)} />
              Voir la main de l'autre joueur
            </label>
            <label className="flex items-center gap-2">
              <input type="checkbox" checked={pauseSurLaPile} onChange={(e) => onPauseSurLaPile(e.target.checked)} />
              S'arrêter sur la pile (pour répondre)
            </label>
            <button className={bouton} onClick={onPasser} disabled={partie.partieTerminee || partie.declaration !== 'aucune' || partie.choixEnAttente !== null}>
              {partie.joueurs[partie.joueurAttendu].nom} passe la priorité
            </button>
            <button className={bouton} onClick={onAbandonner} disabled={partie.partieTerminee}>{partie.joueurs[partie.joueurAttendu].nom} abandonne</button>
            <button className={bouton} onClick={() => setChoixDecks(true)}>Nouvelle partie</button>
            <button className={bouton} onClick={() => onNouvelle('?bac=1')}>Bac à sable</button>
            <div className="text-xs opacity-70">graine {partie.graine}{partie.modeBac ? ' · bac à sable' : ''}</div>
          </div>
        </details>
      </div>

      {choixDecks && (
        <ChoixDecksComponent joueurs={partie.joueurs.map((j) => j.nom)} onLancer={lancer} onFermer={() => setChoixDecks(false)} />
      )}

      {/* Joueur du bas */}
      <div>
        {carteJoueur(1)}
      </div>
    </div>
  )
}

export default InfoPartieComponent