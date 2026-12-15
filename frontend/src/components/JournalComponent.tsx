import { useState } from "react"
import type { Evenement } from "../interfaces/Partie"
import { lireExplication } from "../api"
import PanneauComponent from "./PanneauComponent"
import TracesComponent from "./TracesComponent"

interface JournalProps {
  evenements: Evenement[]
}

function JournalComponent({ evenements }: JournalProps) {
  const [chaine, setChaine] = useState<Evenement[]>([])
  const [depiles, setDepiles] = useState<number[]>([])

  async function expliquer(id: number) {
    setChaine(await lireExplication(id))
  }

  function basculer(id: number) {
    setDepiles((ids) => ids.includes(id) ? ids.filter((i) => i !== id) : [...ids, id])
  }

  // règles exécutées entre l'événement précédent et celui-ci
  function traces(id: number) {
    const ouvert = depiles.includes(id)
    return (
      <>
        <button className="px-1 text-[0.65rem] text-[#9fc3e7] underline opacity-80 hover:opacity-100" aria-expanded={ouvert} onClick={() => basculer(id)}>
          {ouvert ? 'replier les traces' : 'dépiler les traces'}
        </button>
        {ouvert && <TracesComponent id={id} evenements={evenements} />}
      </>
    )
  }

  const recents = evenements.slice(-60).reverse()
  return (
    <PanneauComponent titre="Journal" className="min-h-0 flex-1">
      {chaine.length > 0 && (
        <div className="rounded-lg border border-[#d8c27c]/60 bg-[#eee2c3] p-2 text-xs text-[#35281a]">
          <div className="mb-1 flex justify-between font-bold">
            Explication
            <button onClick={() => setChaine([])}>×</button>
          </div>
          {chaine.map((e, i) => (
            <div key={e.id}>{i > 0 && '→ '}{e.texte}{e.cr && ` (CR ${e.cr})`}</div>
          ))}
        </div>
      )}
      <ul className="min-h-0 flex-1 overflow-y-auto [scrollbar-color:#6b9b7c_transparent] [scrollbar-width:thin] text-xs">
        {evenements.length > 0 && (
          <li key={evenements.length}>
            <span className="px-1 italic opacity-60">Depuis le dernier événement</span>
            {traces(evenements.length)}
          </li>
        )}
        {recents.map((e) => (
          <li key={e.id}>
            <span
              className={`cursor-pointer rounded px-1 py-0.5 hover:bg-[#41705b] ${e.type === 'refus' ? 'text-[#f3c5b8]' : e.source === 'arbitre' ? 'text-[#e4d194]' : ''}`}
              onClick={() => void expliquer(e.id)}
            >
              <span className="opacity-50">[{e.id}] </span>{e.texte}
            </span>
            {traces(e.id)}
          </li>
        ))}
      </ul>
    </PanneauComponent>
  )
}

export default JournalComponent
