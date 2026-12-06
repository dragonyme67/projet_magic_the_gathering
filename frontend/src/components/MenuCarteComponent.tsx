import { useState } from "react"
import type { CarteEnJeu } from "../interfaces/Partie"
import ModalComponent from "./ModalComponent"

export interface ActionsDeCarte {
  onJouerTerrain: () => void
  onLancer: (x: number, mode: number) => void
  onMana: (rang: number, couleur: string | null) => void
  onActiver: (indice: number) => void
  onPiloter: (force: number) => void
  onFermer: () => void
}

interface MenuProps extends ActionsDeCarte {
  carte: CarteEnJeu
  zone: 'main' | 'champ' | 'cimetiere' | 'exil'
  aLaMain: boolean
}

const TOUTES = ['W', 'U', 'B', 'R', 'G']

function couleursDuTexte(texte: string): string[] {
  if (texte.includes('any color')) return TOUTES
  const trouvees: string[] = []
  for (const symbole of texte.matchAll(/\{([WUBRGC])\}/g)) {
    if (!trouvees.includes(symbole[1])) trouvees.push(symbole[1])
  }
  return trouvees
}

const bouton = 'rounded-lg border border-[#d8c27c]/60 bg-[#41705b] px-3 py-1 text-left hover:bg-[#53876f] disabled:opacity-40'

function MenuCarteComponent({ carte, zone, aLaMain, onJouerTerrain, onLancer, onMana, onActiver, onPiloter, onFermer }: MenuProps) {
  const [x, setX] = useState(0)
  const [mode, setMode] = useState(0)
  const modes = (carte.description.match(/•/g) ?? []).length
  const equipage = carte.description.match(/Crew (\d+)/)
  const capacitesDeMana = carte.capacites.filter((c) => c.genre === 'mana')

  return (
    <ModalComponent titre={carte.nom} onFermer={onFermer}>
      <div className="flex gap-4">
        <img src={carte.image} alt={carte.nom} className="w-56 rounded-xl" />
        <div className="flex flex-1 flex-col gap-2">
          <div className="text-sm opacity-80">{carte.typeAffiche} {carte.mana}</div>
          <div className="whitespace-pre-line text-sm">{carte.description}</div>

          {!aLaMain && <div className="italic opacity-80">Ce n'est pas à son propriétaire d'agir : on ne peut que regarder cette carte.</div>}

          {aLaMain && zone === 'main' && carte.estTerrain && (
            <button className={bouton} onClick={onJouerTerrain}>Jouer ce terrain</button>
          )}
          {aLaMain && zone === 'main' && !carte.estTerrain && (
            <div className="flex flex-col gap-2">
              {carte.mana.includes('{X}') && (
                <label className="flex items-center gap-2">X =
                  <input type="number" min={0} value={x} onChange={(e) => setX(Math.max(0, Number(e.target.value)))} className="w-16 rounded border border-[#cfe0d0]/40 bg-[#10241c] px-1" />
                </label>
              )}
              {modes > 0 && (
                <label className="flex items-center gap-2">Mode
                  <select value={mode} onChange={(e) => setMode(Number(e.target.value))} className="rounded border border-[#cfe0d0]/40 bg-[#10241c] px-1">
                    {Array.from({ length: modes }, (_, i) => <option key={i} value={i}>{i + 1}</option>)}
                  </select>
                </label>
              )}
              <button className={bouton} onClick={() => onLancer(x, mode)}>Lancer ce sort ({carte.mana || 'sans coût'})</button>
            </div>
          )}

          {aLaMain && zone === 'champ' && (
            <div className="flex flex-col gap-1">
              {capacitesDeMana.map((capacite, rang) => (
                <div key={capacite.indice} className="flex flex-wrap items-center gap-1">
                  <span className="text-sm">Mana : {capacite.texte}</span>
                  {couleursDuTexte(capacite.texte).map((couleur) => (
                    <button key={couleur} className={bouton} onClick={() => onMana(rang, couleur)}>{couleur}</button>
                  ))}
                </div>
              ))}
              {carte.capacites.filter((c) => c.genre === 'activee' || c.genre === 'loyaute').map((capacite) => (
                <button key={capacite.indice} className={bouton} disabled={!capacite.supportee} onClick={() => onActiver(capacite.indice)}>
                  Activer : {capacite.texte}{capacite.supportee ? '' : ' (non géré)'}
                </button>
              ))}
              {equipage && (
                <button className={bouton} onClick={() => onPiloter(Number(equipage[1]))}>Piloter (équipage {equipage[1]})</button>
              )}
              {capacitesDeMana.length === 0 && carte.capacites.filter((c) => c.genre === 'activee' || c.genre === 'loyaute').length === 0 && !equipage && (
                <div className="italic opacity-80">Aucune action à cette étape : l'attaque se déclare à l'étape des attaquants.</div>
              )}
            </div>
          )}
        </div>
      </div>
    </ModalComponent>
  )
}

export default MenuCarteComponent
