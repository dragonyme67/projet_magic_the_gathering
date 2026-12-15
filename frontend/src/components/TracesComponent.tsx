import { useEffect, useState } from "react"
import type { Evenement, LigneDeTrace } from "../interfaces/Partie"
import { lireTraces } from "../api"

interface TracesProps {
  id: number
  evenements: Evenement[]   // relu quand le journal change
}

const STYLES: Record<LigneDeTrace['genre'], string> = {
  coup: '',
  regle: 'mt-1 font-bold text-[#e4d194]',
  ajoute: 'pl-3 text-[#9fd6a3]',
  retire: 'pl-3 text-[#f3a898]',
}

const bandeau = 'mt-2 rounded bg-[#41705b]/70 px-1 py-0.5 font-sans font-bold text-[#f2efe4] first:mt-0'

// une partie par action : d'abord la fin de l'action précédente, puis chaque nouvelle action
function decouper(lignes: LigneDeTrace[]): LigneDeTrace[][] {
  const parties: LigneDeTrace[][] = [[]]
  for (const ligne of lignes) {
    if (ligne.genre === 'coup') parties.push([])
    else parties[parties.length - 1].push(ligne)
  }
  return parties
}

function TracesComponent({ id, evenements }: TracesProps) {
  const [lignes, setLignes] = useState<LigneDeTrace[] | null>(null)
  const [erreur, setErreur] = useState<string | null>(null)

  useEffect(() => {
    let ignore = false
    lireTraces(id)
      .then((l) => { if (!ignore) { setLignes(l); setErreur(null) } })
      .catch((e: Error) => { if (!ignore) setErreur(e.message) })
    return () => { ignore = true }
  }, [id, evenements])

  function contenu(ligne: LigneDeTrace) {
    if (ligne.genre === 'ajoute') return `+ ${ligne.faits}`
    if (ligne.genre === 'retire') return `− ${ligne.faits}`
    return <>{ligne.regle} <span className="font-normal text-[#f2efe4] opacity-60">{ligne.faits}</span></>
  }

  if (erreur) return <p className="px-1 text-[#f3c5b8]">{erreur}</p>
  if (!lignes) return <p className="px-1 opacity-60">Lecture des traces…</p>

  const precedent = evenements.find((e) => e.id === id - 1)
  const arrivee = evenements.find((e) => e.id === id)
  const [suite, ...actions] = decouper(lignes)
  return (
    <div className="my-1 ml-2 rounded border-l-2 border-[#9fc3e7]/60 bg-[#10241c]/50 p-1 font-mono text-[0.65rem] leading-snug break-words">
      {lignes.length === 0 && <div className="opacity-60">aucune règle</div>}
      {suite.length > 0 && <div className={bandeau}>{precedent ? `Suite de [${precedent.id}] ${precedent.texte}` : 'Début'}</div>}
      {suite.map((ligne, i) => <div key={i} className={STYLES[ligne.genre]}>{contenu(ligne)}</div>)}
      {actions.map((action, i) => (
        <div key={i}>
          <div className={bandeau}>Nouvelle action d'un joueur</div>
          {action.map((ligne, j) => <div key={j} className={STYLES[ligne.genre]}>{contenu(ligne)}</div>)}
        </div>
      ))}
      {arrivee && lignes.length > 0 && <div className={bandeau}>→ [{arrivee.id}] {arrivee.texte}</div>}
    </div>
  )
}

export default TracesComponent
