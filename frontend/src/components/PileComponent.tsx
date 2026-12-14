import type { Partie } from "../interfaces/Partie"
import CarteJeuComponent from "./CarteJeuComponent"
import formaterDescription from "../utils/formaterDescription"

// ligne « • … » du mode choisi, dans le texte affiché de la carte
function texteDuMode(description: string, mode: number): string | undefined {
  return description.split('\n').filter((ligne) => ligne.trim().startsWith('•'))[mode]
}

function PileComponent({ partie }: { partie: Partie }) {
  const elements = [...partie.pile].reverse()
  return (
    <div className="flex min-h-0 flex-1 flex-col gap-1">
      <h3 className="font-titre text-base font-bold text-[#e4d194]">Pile ({elements.length}) — le sommet en premier</h3>
      <div className="min-h-0 flex-1 overflow-y-auto">
        {elements.length === 0 && <div className="text-xs italic opacity-60">vide</div>}
        {elements.map((element, i) => (
          <div key={i} className="mb-1 flex gap-2 rounded border border-[#cfe0d0]/30 bg-[#2a4d3f]/60 p-1 text-xs">
            <div className="h-24 w-16 shrink-0"><CarteJeuComponent carte={element.source} /></div>
            <div>
              <div className="font-bold">{element.genre === 'sort' ? 'Sort' : element.genre === 'capacite_activee' ? 'Capacité activée' : 'Capacité déclenchée'}</div>
              <div>de {partie.joueurs[element.controleur].nom}</div>
              {element.capacite >= 0 && element.source.capacites[element.capacite] && <div className="italic">{formaterDescription(element.source.capacites[element.capacite].texteAffiche)}</div>}
              {element.mode >= 0 && <div className="italic">mode : {formaterDescription(texteDuMode(element.source.description, element.mode) ?? `option ${element.mode + 1}`)}</div>}
              {element.x > 0 && <div>X = {element.x}</div>}
              {element.cibles.map((cible, j) => (
                <div key={j}>cible : {cible.nom ?? (cible.joueur ? partie.joueurs[cible.id].nom : `carte ${cible.id}`)}</div>
              ))}
            </div>
          </div>
        ))}
        {partie.declencheursEnAttente.map((d, i) => (
          <div key={i} className="mb-1 rounded border border-dashed border-[#d8c27c]/60 p-1 text-xs">
            En attente : {d.source.nom} ({partie.joueurs[d.controleur].nom}) — {formaterDescription(d.texte)}
          </div>
        ))}
      </div>
    </div>
  )
}

export default PileComponent
