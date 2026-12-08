import { useState } from "react"
import type { CarteEnJeu, JoueurPartie } from "../interfaces/Partie"
import CarteJeuComponent from "./CarteJeuComponent"
import ModalComponent from "./ModalComponent"
import formaterDescription from "../utils/formaterDescription"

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
const DOS = "https://media.wizards.com/2022/images/daily/en_7C0yERSDK6.png"

function PileComponent({ nom, cartes, onOuvrir }: { nom: string; cartes: CarteEnJeu[]; onOuvrir: () => void }) {
  const dessus = cartes[cartes.length - 1]
  return (
    <div className="flex h-full min-h-0 w-full flex-col items-center gap-1 overflow-hidden">
      <span className="text-sm">{nom} ({cartes.length})</span>
      <div className="min-h-0 flex-1 cursor-pointer" onClick={onOuvrir}>
        {dessus ? <CarteJeuComponent carte={dessus} /> : <div className="flex h-full items-center rounded-xl border border-dashed border-[#cfe0d0]/35 px-2 text-sm italic opacity-60">vide</div>}
      </div>
    </div>
  )
}

function PiocheComponent({ nombre }: { nombre: number }) {
  return (
    <div className="flex h-full min-h-0 w-full flex-col items-center gap-1 overflow-hidden">
      <span className="text-sm">Pioche</span>
      <div className="relative min-h-0 flex-1">
        <img src={DOS} alt={`${nombre} cartes dans la pioche`} className="block h-full object-contain rounded-xl" />
        <span className="absolute inset-x-0 bottom-2 mx-auto w-fit min-w-8 rounded-full bg-[#2a4d3f]/90 px-2 py-0.5 text-center font-titre font-bold text-[#e4d194] ring-1 ring-[#d8c27c]/50">{nombre}</span>
      </div>
    </div>
  )
}

function JoueurComponent({ joueur, indice, enHaut, actif, attendu, mainVisible, selection, etiquettes, onCarte }: JoueurProps) {
  const [ouverte, setOuverte] = useState<ZoneClic | null>(null)

  const entete = (
    <div className={`flex flex-wrap items-center gap-3 rounded-lg border px-3 py-1 ${attendu ? 'border-[#d8c27c] bg-[#41705b]/70' : 'border-[#cfe0d0]/25 bg-[#2a4d3f]/50'}`}>
      <span className="font-titre text-lg font-bold">{joueur.nom}{actif ? ' ▶' : ''}{joueur.perdu ? ' (a perdu)' : ''}</span>
      <span className="font-bold tabular-nums">{joueur.vie} PV</span>

      {/* Énergie : Quantité + 1 seule icône {E} */}
      {joueur.energie > 0 && (
        <span className="flex items-center gap-1 text-sm bg-[#10241c]/50 px-2 py-0.5 rounded-full border border-[#d8c27c]/30">
          <span className="font-bold">{joueur.energie}</span>
          <span>{formaterDescription('{E}')}</span>
        </span>
      )}

      {/* Réserve de Mana : Quantité + 1 seule icône de couleur {W}, {U}, {B}, {R}, {G}, {C} */}
      <span className="flex items-center gap-1.5 text-sm">
        mana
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
        {SYMBOLES.every((s) => (joueur.reserve[s] ?? 0) === 0) && <span className="opacity-60">aucun</span>}
      </span>
    </div>
  )

  const champ = (
    <div className="min-h-0 flex-[3] overflow-hidden rounded-lg border-y border-gray-400 bg-gray-500 p-2">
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

  const bas = (
    <div className="flex min-h-0 flex-[2] gap-2">
      <div className="w-20 shrink-0 rounded-lg bg-gray-500 p-1"><PileComponent nom="Exil" cartes={joueur.exil} onOuvrir={() => setOuverte('exil')} /></div>
      <div className="min-w-0 flex-1 overflow-hidden rounded-lg border-y border-gray-400 bg-red-200 p-2">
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
      <div className="w-20 shrink-0 rounded-lg bg-gray-500 p-1"><PiocheComponent nombre={joueur.bibliotheque} /></div>
      <div className="w-20 shrink-0 rounded-lg bg-gray-500 p-1"><PileComponent nom="Cimetière" cartes={joueur.cimetiere} onOuvrir={() => setOuverte('cimetiere')} /></div>
    </div>
  )

  return (
    <div className="flex min-h-0 flex-1 flex-col gap-1">
      {enHaut ? <>{entete}{bas}{champ}</> : <>{champ}{bas}{entete}</>}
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