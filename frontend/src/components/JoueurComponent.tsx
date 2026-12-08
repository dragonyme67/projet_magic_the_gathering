import { useState } from "react"
import type { CarteEnJeu, JoueurPartie } from "../interfaces/Partie"
import CarteJeuComponent from "./CarteJeuComponent"
import ModalComponent from "./ModalComponent"
import formaterDescription from "../utils/formaterDescription"
import { PaquetVisibleComponent, PiocheComponent } from './PileCarteComponent'

export type ZoneClic = 'main' | 'champ' | 'cimetiere' | 'exil'

interface JoueurProps {
  joueur: JoueurPartie
  indice: number
  enHaut: boolean
  actif: boolean
  attendu: boolean
  mainVisible: boolean
  selection: number[]
  etiquettes: Record<number, string>
  onCarte: (carte: CarteEnJeu, zone: ZoneClic, proprietaire: number) => void
}

const SYMBOLES = ['W', 'U', 'B', 'R', 'G', 'C']
const COULEURS: Record<string, string> = { W: '#f3ecc8', U: '#7db3e6', B: '#8a7f8c', R: '#e87c63', G: '#7bc27f', C: '#d9d9d9' }

function JoueurComponent({ joueur, indice, enHaut, actif, attendu, mainVisible, selection, etiquettes, onCarte }: JoueurProps) {
  const [ouverte, setOuverte] = useState<ZoneClic | null>(null)

  const entete = (
    <div className={`flex flex-wrap items-center gap-3 rounded-lg border px-3 py-1 bg-gray-500 ${attendu ? 'border-[#d8c27c]' : 'border-[#cfe0d0]/25'}`}>
      <span className="font-titre text-lg font-bold">{joueur.nom}{actif ? ' ▶' : ''}{joueur.perdu ? ' (a perdu)' : ''}</span>
      <span className="font-bold tabular-nums">{joueur.vie} PV</span>

      {joueur.energie > 0 && (
        <span className="flex items-center gap-1 text-sm bg-[#10241c]/50 px-2 py-0.5 rounded-full border border-[#d8c27c]/30">
          <span className="font-bold">{joueur.energie}</span>
          <span>{formaterDescription('{E}')}</span>
        </span>
      )}

      <span className="flex items-center gap-1.5 text-sm">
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
        {SYMBOLES.every((s) => (joueur.reserve[s] ?? 0) === 0) && <span className="opacity-60">Pas de mana</span>}
      </span>
    </div>
  )

  const champ = (
    <div className="min-h-0 flex-[3] overflow-hidden rounded-lg border-y border-gray-400 bg-yellow-800 p-2">
      <div className="grid h-full grid-flow-col auto-cols-[minmax(0,1fr)] gap-1">
        {joueur.champ_de_bataille.map((carte) => (
          <CarteJeuComponent
            key={carte.id}
            carte={carte}
            selectionnee={selection.includes(carte.id)}
            etiquette={etiquettes[carte.id]}
            onClick={() => onCarte(carte, 'champ', indice)}
          />
        ))}
      </div>
    </div>
  )

  const zone_main = (
    <div className="flex min-h-0 flex-[2] gap-2">
      <div className="w-20 shrink-0 rounded-lg bg-yellow-800 p-1"><PaquetVisibleComponent nom="Exil" cartes={joueur.exil} onOuvrir={() => setOuverte('exil')} /></div>
      <div className="min-w-0 flex-1 overflow-hidden rounded-lg border-y border-gray-400 bg-yellow-800 p-2">
        <div className="grid h-full grid-flow-col auto-cols-[minmax(0,1fr)] gap-1">
          {joueur.main.map((carte) => (
            <CarteJeuComponent
              key={carte.id}
              carte={carte}
              dos={!mainVisible}
              selectionnee={selection.includes(carte.id)}
              onClick={mainVisible ? () => onCarte(carte, 'main', indice) : undefined}
            />
          ))}
        </div>
      </div>
      <div className="w-20 shrink-0 rounded-lg bg-yellow-800 p-1"><PiocheComponent nombre={joueur.bibliotheque} /></div>
      <div className="w-20 shrink-0 rounded-lg bg-yellow-800 p-1"><PaquetVisibleComponent nom="Cimetière" cartes={joueur.cimetiere} onOuvrir={() => setOuverte('cimetiere')} /></div>
    </div>
  )

  return (
    <div className="flex min-h-0 flex-1 flex-col gap-1">
      {enHaut ? <>{entete}{zone_main}{champ}</> : <>{champ}{zone_main}{entete}</>}
      {ouverte && (
        <ModalComponent titre={`${ouverte === 'exil' ? 'Exil' : 'Cimetière'} de ${joueur.nom}`} onFermer={() => setOuverte(null)}>
          <div className="grid grid-cols-6 gap-2">
            {(ouverte === 'exil' ? joueur.exil : joueur.cimetiere).map((carte) => (
              <div key={carte.id} className="h-48"><CarteJeuComponent carte={carte} /></div>
            ))}
          </div>
        </ModalComponent>
      )}
    </div>
  )
}

export default JoueurComponent