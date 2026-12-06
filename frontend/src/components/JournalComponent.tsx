import { useState } from "react"
import type { Evenement } from "../interfaces/Partie"
import { lireExplication } from "../api"

interface JournalProps {
  evenements: Evenement[]
}

function JournalComponent({ evenements }: JournalProps) {
  const [chaine, setChaine] = useState<Evenement[]>([])

  async function expliquer(id: number) {
    setChaine(await lireExplication(id))
  }

  const recents = evenements.slice(-60).reverse()
  return (
    <div className="flex min-h-0 flex-1 flex-col gap-1">
      <h3 className="font-titre text-base font-bold text-[#e4d194]">Journal (cliquer pour l'explication)</h3>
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
      <ul className="min-h-0 flex-1 overflow-y-auto text-xs">
        {recents.map((e) => (
          <li
            key={e.id}
            className={`cursor-pointer rounded px-1 py-0.5 hover:bg-[#41705b] ${e.type === 'refus' ? 'text-[#f3c5b8]' : e.source === 'arbitre' ? 'text-[#e4d194]' : ''}`}
            onClick={() => expliquer(e.id)}
          >
            <span className="opacity-50">[{e.id}] </span>{e.texte}
          </li>
        ))}
      </ul>
    </div>
  )
}

export default JournalComponent
