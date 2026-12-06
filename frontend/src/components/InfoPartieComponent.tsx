import type { Partie } from "../interfaces/Partie"

const ETAPES: { cle: string; nom: string }[] = [
  { cle: 'entretien', nom: 'Entretien' },
  { cle: 'pioche', nom: 'Pioche' },
  { cle: 'principale1', nom: 'Principale 1' },
  { cle: 'debut_combat', nom: 'Début du combat' },
  { cle: 'attaquants', nom: 'Attaquants' },
  { cle: 'bloqueurs', nom: 'Bloqueurs' },
  { cle: 'degats', nom: 'Dégâts' },
  { cle: 'fin_combat', nom: 'Fin du combat' },
  { cle: 'principale2', nom: 'Principale 2' },
  { cle: 'fin', nom: 'Fin du tour' },
]

interface InfoPartieProps {
  partie: Partie
  voirAdverse: boolean
  onVoirAdverse: (valeur: boolean) => void
  onPasser: () => void
  onAvancer: (cle: string) => void
  onAbandonner: () => void
  onNouvelle: (parametres: string) => void
  onMulligan: () => void
  onGarder: () => void
}

const bouton = 'rounded-full border border-[#d8c27c]/60 bg-[#2a4d3f]/80 px-3 py-1 text-sm font-bold text-[#e4d194] hover:bg-[#41705b] disabled:opacity-40'

function InfoPartieComponent({ partie, voirAdverse, onVoirAdverse, onPasser, onAvancer, onAbandonner, onNouvelle, onMulligan, onGarder }: InfoPartieProps) {
  const attendu = partie.joueurs[partie.joueurAttendu]
  const actif = partie.joueurs[partie.joueurActif]
  const mise = partie.miseEnPlace

  return (
    <div className="flex min-h-0 flex-1 flex-col gap-2 overflow-y-auto p-2 text-sm">
      <div className="rounded-xl border border-[#d8c27c]/45 bg-[#2a4d3f]/60 p-2 text-center">
        <div className="font-titre text-sm italic">Tour {partie.tour} · {actif.nom} joue</div>
        <div className="font-titre text-lg font-bold text-[#e4d194]">À {attendu.nom} d'agir</div>
        {partie.partieTerminee && (
          <div className="mt-1 rounded bg-[#a63d2f] px-2 py-1 font-bold">
            Partie terminée : {partie.vainqueur >= 0 ? `${partie.joueurs[partie.vainqueur].nom} gagne` : 'partie nulle'}
          </div>
        )}
      </div>

      {mise ? (
        <div className="rounded-xl border border-[#d8c27c]/45 bg-[#2a4d3f]/60 p-2">
          <div className="font-bold">Mise en place</div>
          <div className="mb-1">{partie.joueurs[mise.decideur].nom} regarde sa main : mulligans pris {mise.mulligans[mise.decideur]}.</div>
          <div className="flex gap-2">
            <button className={bouton} onClick={onGarder} disabled={partie.choixEnAttente !== null}>Garder</button>
            <button className={bouton} onClick={onMulligan} disabled={partie.choixEnAttente !== null}>Mulligan</button>
          </div>
        </div>
      ) : (
        <ol className="rounded-xl border border-[#cfe0d0]/25 bg-[#2a4d3f]/40 p-1">
          {ETAPES.map((etape) => (
            <li key={etape.cle} className={`rounded px-2 ${partie.etape === etape.cle ? 'bg-[#d8c27c] font-bold text-[#10241c]' : 'opacity-70'}`}>{etape.nom}</li>
          ))}
        </ol>
      )}

      {!mise && (
        <div className="flex flex-col gap-1">
          <button className={bouton} onClick={onPasser} disabled={partie.partieTerminee || partie.declaration !== 'aucune' || partie.choixEnAttente !== null}>
            {attendu.nom} passe la priorité
          </button>
          <select
            className="rounded border border-[#cfe0d0]/40 bg-[#2a4d3f] px-2 py-1"
            value=""
            onChange={(e) => e.target.value && onAvancer(e.target.value)}
            disabled={partie.partieTerminee}
          >
            <option value="">Avancer jusqu'à…</option>
            {ETAPES.map((etape) => <option key={etape.cle} value={etape.cle}>{etape.nom}</option>)}
          </select>
          <div className="text-xs opacity-80">Priorité : {partie.joueurs[partie.joueurAvecPriorite].nom} · passes : {partie.passesConsecutives}</div>
        </div>
      )}

      <label className="flex items-center gap-2">
        <input type="checkbox" checked={voirAdverse} onChange={(e) => onVoirAdverse(e.target.checked)} />
        Voir la main de l'autre joueur
      </label>

      <div className="mt-auto flex flex-col gap-1">
        <button className={bouton} onClick={onAbandonner} disabled={partie.partieTerminee}>{attendu.nom} abandonne</button>
        <button className={bouton} onClick={() => onNouvelle('')}>Nouvelle partie (règles complètes)</button>
        <button className={bouton} onClick={() => onNouvelle('?rapide=1')}>Nouvelle partie rapide</button>
        <button className={bouton} onClick={() => onNouvelle('?bac=1&rapide=1')}>Bac à sable</button>
        <div className="text-xs opacity-70">graine {partie.graine}{partie.modeBac ? ' · bac à sable' : ''}</div>
      </div>
    </div>
  )
}

export default InfoPartieComponent
