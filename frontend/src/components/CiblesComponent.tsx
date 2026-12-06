import { useState } from "react"
import type { Cible } from "../interfaces/Partie"
import ModalComponent from "./ModalComponent"

interface CiblesProps {
  titre: string
  exigences: Cible[][]
  onConfirmer: (cibles: Cible[]) => void
  onFermer: () => void
}

function CiblesComponent({ titre, exigences, onConfirmer, onFermer }: CiblesProps) {
  const [choix, setChoix] = useState<(Cible | null)[]>(exigences.map(() => null))
  const complet = choix.every((c) => c !== null)

  return (
    <ModalComponent titre={titre} onFermer={onFermer}>
      {exigences.map((possibles, i) => (
        <div key={i} className="mb-3">
          <div className="mb-1 font-bold">Cible {i + 1}</div>
          {possibles.length === 0 && <div className="italic text-[#f3c5b8]">Aucune cible légale.</div>}
          <div className="flex flex-wrap gap-2">
            {possibles.map((cible) => {
              const selectionnee = choix[i]?.id === cible.id && choix[i]?.joueur === cible.joueur
              return (
                <button
                  key={`${cible.joueur}-${cible.id}`}
                  className={`rounded-lg border px-3 py-1 ${selectionnee ? 'border-[#e4d194] bg-[#d8c27c] text-[#10241c]' : 'border-[#cfe0d0]/40 bg-[#41705b]'}`}
                  onClick={() => setChoix(choix.map((c, j) => (j === i ? cible : c)))}
                >
                  {cible.joueur ? `Joueur ${cible.nom}` : `${cible.nom} (n°${cible.id})`}
                </button>
              )
            })}
          </div>
        </div>
      ))}
      <button
        className="rounded-lg border border-[#d8c27c]/60 bg-[#41705b] px-4 py-1 font-bold disabled:opacity-40"
        disabled={!complet}
        onClick={() => onConfirmer(choix as Cible[])}
      >
        Confirmer
      </button>
    </ModalComponent>
  )
}

export default CiblesComponent
