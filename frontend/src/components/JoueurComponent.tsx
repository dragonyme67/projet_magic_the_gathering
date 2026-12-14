import { useState } from "react"
import type { CarteEnJeu, JoueurPartie } from "../interfaces/Partie"
import CarteJeuComponent from "./CarteJeuComponent"
import ModalComponent from "./ModalComponent"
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
  attaches: CarteEnJeu[]  // équipements et auras de toute la partie, attachés à un permanent non-terrain
  onCarte: (carte: CarteEnJeu, zone: ZoneClic, proprietaire: number) => void
}

function JoueurComponent({ joueur, indice, enHaut, mainVisible, selection, etiquettes, attaches, onCarte }: JoueurProps) {
  const [ouverte, setOuverte] = useState<ZoneClic | null>(null)

  // Séparation des terrains et des non-terrains sur le champ de bataille
  const terrains = joueur.champ_de_bataille.filter((carte) => carte.estTerrain)
  // une carte attachée est montrée sous son hôte, même si l'hôte est de l'autre côté
  const autresPermanents = joueur.champ_de_bataille.filter((carte) => !carte.estTerrain && !attaches.some((a) => a.id === carte.id))

  // Regroupement des terrains par nom
  const groupesTerrains = terrains.reduce<Record<string, CarteEnJeu[]>>((acc, carte) => {
    const cle = carte.nom ?? 'Terrain'
    if (!acc[cle]) acc[cle] = []
    acc[cle].push(carte)
    return acc
  }, {})

  const champ = (
    <div className="flex min-h-0 flex-[3] gap-2 overflow-hidden rounded-lg border-y border-gray-400 bg-yellow-800 p-2">
      {/* Zone Autres Permanents (Champ de bataille) */}
      <div className="relative min-w-0 flex-[2] overflow-hidden rounded border border-yellow-900/40 p-1">
        <span className="absolute left-2 top-1 select-none text-xs font-bold uppercase tracking-wider text-white/20 pointer-events-none z-0">
          Champ de bataille
        </span>
        <div className="grid h-full grid-flow-col auto-cols-[minmax(0,1fr)] gap-1 pt-4">
          {autresPermanents.map((hote) => {
            const carteHote = (
              <CarteJeuComponent
                key={hote.id}
                carte={hote}
                selectionnee={selection.includes(hote.id)}
                etiquette={etiquettes[hote.id]}
                onClick={() => onCarte(hote, 'champ', indice)}
              />
            )
            const dessous = attaches.filter((a) => a.attacheA === hote.id)
            if (dessous.length === 0) return carteHote
            // équipements et auras derrière leur hôte, décalés vers le haut à gauche ; l'hôte garde sa taille
            return (
              <div key={hote.id} className="relative h-full min-h-0 min-w-0">
                {dessous.map((carte, rang) => (
                  <div
                    key={carte.id}
                    className="absolute inset-0"
                    style={{ zIndex: rang, transform: `translate(${-(dessous.length - rang) * 14}px, ${-(dessous.length - rang) * 10}px)` }}
                  >
                    <CarteJeuComponent
                      carte={carte}
                      selectionnee={selection.includes(carte.id)}
                      etiquette={etiquettes[carte.id]}
                      onClick={() => onCarte(carte, 'champ', carte.controleur)}
                    />
                  </div>
                ))}
                <div className="relative h-full" style={{ zIndex: dessous.length }}>{carteHote}</div>
              </div>
            )
          })}
        </div>
      </div>
      {/* Zone Terrains */}
      <div className="relative flex flex-1 flex-col min-w-0 overflow rounded border border-yellow-900/60 bg-yellow-950/20 p-1">
        <span className="select-none text-xs font-bold uppercase tracking-wider text-white/20 pointer-events-none z-10 shrink-0">
          Terrains
        </span>
        <div className="flex flex-1 min-h-0 gap-2 items-start pt-1">
          {Object.entries(groupesTerrains).map(([nomGroupe, cartes]) => (
            <div key={nomGroupe} className="flex h-1/2 shrink-0 items-start">
              {cartes.map((carte, index) => (
                <div
                  key={carte.id}
                  className={`h-full shrink-0 aspect-[5/7] transition-all bg-yellow-900 rounded-xl ${index > 0 ? '-ml-10' : ''}`}
                  style={{ zIndex: index + 1 }}
                >
                  <CarteJeuComponent
                    carte={carte}
                    selectionnee={selection.includes(carte.id)}
                    etiquette={etiquettes[carte.id]}
                    onClick={() => onCarte(carte, 'champ', indice)}
                  />
                </div>
              ))}
            </div>
          ))}
        </div>
      </div>
    </div>
      
      
  )

  {/* Zone joueur hors champ de bataille */}
  const zone_joueur = (
    <div className="flex min-h-0 flex-[2] gap-8 w-full">
      {/* Exil */}
      <div className="relative flex-1 min-w-0 flex flex-col rounded-lg bg-yellow-800 p-1">
        <span className="select-none text-xs font-bold uppercase tracking-wider text-white/20 pointer-events-none mb-1 z-0">
          Exil
        </span>
        <div className="flex-1 min-h-0">
          <PaquetVisibleComponent cartes={joueur.exil} onOuvrir={() => setOuverte('exil')} />
        </div>
      </div>

      {/* Zone de la main */}
      <div className="relative flex-3 min-w-0 overflow-hidden rounded-lg border-y border-gray-400 bg-yellow-800 p-2 flex justify-center items-center">
        <span className="absolute left-2 top-1 select-none text-xs font-bold uppercase tracking-wider text-white/20 pointer-events-none z-0">
          Main
        </span>
        <div className="flex h-full items-center justify-center min-w-0 pt-2">
          {joueur.main.map((carte, index) => (
            <div
              key={carte.id}
              className={`h-full shrink-0 aspect-[5/7] transition-all ${index > 0 ? '-ml-6 sm:-ml-8' : ''}`}
              style={{ zIndex: index + 1 }}
            >
              <CarteJeuComponent
                carte={carte}
                dos={!mainVisible}
                selectionnee={selection.includes(carte.id)}
                onClick={mainVisible ? () => onCarte(carte, 'main', indice) : undefined}
              />
            </div>
          ))}
        </div>
      </div>

      {/* Pioche */}
      <div className="relative flex-1 min-w-0 flex flex-col rounded-lg bg-yellow-800 p-1">
        <span className="select-none text-xs font-bold uppercase tracking-wider text-white/20 pointer-events-none mb-1 z-0">
          Pioche
        </span>
        <div className="flex-1 min-h-0">
          <PiocheComponent nombre={joueur.bibliotheque} />
        </div>
      </div>

      {/* Cimetière */}
      <div className="relative flex-1 min-w-0 flex flex-col rounded-lg bg-yellow-800 p-1">
        <span className="select-none text-xs font-bold uppercase tracking-wider text-white/20 pointer-events-none mb-1 z-0">
          Cimetière
        </span>
        <div className="flex-1 min-h-0">
          <PaquetVisibleComponent cartes={joueur.cimetiere} onOuvrir={() => setOuverte('cimetiere')} />
        </div>
      </div>
    </div>
  )

  return (
    <div className="flex min-h-0 flex-1 flex-col gap-1">
      {enHaut ? <>{zone_joueur}{champ}</> : <>{champ}{zone_joueur}</>}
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