import type { Partie } from "../interfaces/Partie"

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

  const carteJoueur = (indice: number) => {
    const joueur = partie.joueurs[indice]
    return (
      <div className={`rounded-xl border bg-[#2a4d3f]/50 p-2 text-center ${indice === partie.joueurActif ? 'border-[#d8c27c] text-[#e4d194]' : 'border-[#cfe0d0]/25 text-[#f2efe4]/80'}`}>
        <div className="font-titre text-lg font-bold">{joueur.nom}</div>
        <div className="font-titre text-4xl font-bold tabular-nums">{joueur.vie}</div>
        <div className="font-titre text-xs italic">points de vie</div>
      </div>
    )
  }

  return (
    <div className="flex min-h-0 flex-1 flex-col gap-2 overflow-y-auto p-2 text-sm">
      {carteJoueur(0)}

      <div className="rounded-xl border border-[#d8c27c]/45 bg-[#2a4d3f]/60 p-2 text-center">
        <div className="font-titre italic">Tour {partie.tour}</div>
        <div className="font-titre text-lg font-bold text-[#e4d194]">{actif.nom} joue</div>
        <div>{ETAPES[partie.etape] ?? partie.etape}</div>
      </div>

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
          <button className={bouton} onClick={() => onNouvelle('')}>Nouvelle partie</button>
          <button className={bouton} onClick={() => onNouvelle('?bac=1')}>Bac à sable</button>
          <div className="text-xs opacity-70">graine {partie.graine}{partie.modeBac ? ' · bac à sable' : ''}</div>
        </div>
      </details>

      <div className="mt-auto">{carteJoueur(1)}</div>
    </div>
  )
}

export default InfoPartieComponent
