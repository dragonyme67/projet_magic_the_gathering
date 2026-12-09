import { useState } from "react"
import type { CarteEnJeu } from "../interfaces/Partie"
import ModalComponent from "./ModalComponent"
import formaterDescription, { formaterManque } from "../utils/formaterDescription"
import { couleursDuTexte } from "../utils/couleursMana"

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

const boutonStyle = 'rounded-lg border border-[#d8c27c]/60 bg-[#41705b] px-3 py-1 text-left hover:bg-[#53876f] disabled:opacity-40'

function MenuCarteComponent({
  carte,
  zone,
  aLaMain,
  onJouerTerrain,
  onLancer,
  onMana,
  onActiver,
  onPiloter,
  onFermer
}: MenuProps) {
  const [x, setX] = useState(0)
  const [mode, setMode] = useState(0)

  const modesCount = (carte.description.match(/•/g) ?? []).length
  const matchEquipage = carte.description.match(/Crew (\d+)/)
  const forceEquipage = matchEquipage ? Number(matchEquipage[1]) : null

  const capacitesMana = carte.capacites.filter((c) => c.genre === 'mana')
  const capacitesAutres = carte.capacites.filter((c) => c.genre === 'activee' || c.genre === 'loyaute')
  // la réserve de mana suffit-elle ? (recalculé à chaque ouverture : produire du mana puis revenir active le bouton)
  const aUnX = carte.mana.includes('{X}')
  const manqueAuLancement = carte.manaManquant > 0 ? carte.manaManquant : (aUnX && x > carte.xMaximum ? x - carte.xMaximum : 0)

  const aAucuneActionSurLeChamp = capacitesMana.length === 0 && capacitesAutres.length === 0 && !forceEquipage

  return (
    <ModalComponent titre={carte.nom} onFermer={onFermer}>
      <div className="flex gap-4">
        <img src={carte.image} alt={carte.nom} className="w-56 rounded-xl shrink-0" />
        
        <div className="flex flex-1 flex-col gap-3">
          {/* En-tête : Type & Mana */}
          <div className="flex items-center gap-2 text-sm opacity-80">
            <span>{carte.typeAffiche}</span>
            {carte.mana && <span>• {formaterDescription(carte.mana)}</span>}
          </div>

          {/* Description complète avec symboles formatés */}
          <div className="whitespace-pre-line text-sm">
            {formaterDescription(carte.description)}
          </div>

          <hr className="border-[#cfe0d0]/20 my-1" />

          {/* ZONE ACTIONS (sous la description) */}
          {!aLaMain && (
            <div className="italic opacity-80 text-sm">
              Ce n'est pas à son propriétaire d'agir : on ne peut que regarder cette carte.
            </div>
          )}

          {/* ACTIONS EN MAIN */}
          {aLaMain && zone === 'main' && (
            <div className="flex flex-col gap-2">
              {carte.estTerrain ? (
                <button className={boutonStyle} onClick={onJouerTerrain}>
                  Jouer ce terrain
                </button>
              ) : (
                <>
                  {aUnX && (
                    <label className="flex items-center gap-2 text-sm">
                      X =
                      <input
                        type="number"
                        min={0}
                        value={x}
                        onChange={(e) => setX(Math.max(0, Number(e.target.value)))}
                        className="w-16 rounded border border-[#cfe0d0]/40 bg-[#10241c] px-1"
                      />
                    </label>
                  )}

                  {modesCount > 0 && (
                    <label className="flex items-center gap-2 text-sm">
                      Mode
                      <select
                        value={mode}
                        onChange={(e) => setMode(Number(e.target.value))}
                        className="rounded border border-[#cfe0d0]/40 bg-[#10241c] px-1"
                      >
                        {Array.from({ length: modesCount }, (_, i) => (
                          <option key={i} value={i}>Mode {i + 1}</option>
                        ))}
                      </select>
                    </label>
                  )}

                  <button className={boutonStyle} disabled={manqueAuLancement > 0 || carte.energieManquante > 0} onClick={() => onLancer(x, mode)}>
                    Lancer ce sort ({carte.mana ? formaterDescription(carte.mana) : 'sans coût'})
                    {formaterManque(manqueAuLancement, carte.energieManquante)}
                  </button>
                </>
              )}
            </div>
          )}

          {/* ACTIONS SUR LE CHAMP DE BATAILLE */}
          {aLaMain && zone === 'champ' && (
            <div className="flex flex-col gap-2">
              {/* Capacités de mana */}
              {capacitesMana.map((capacite, rang) => {
                const couleurs = couleursDuTexte(capacite.texte)
                return (
                  <div key={capacite.indice} className="flex flex-wrap items-center gap-2">
                    <span className="text-sm">Mana : {formaterDescription(capacite.texteAffiche)}{formaterManque(0, capacite.energieManquante)}</span>
                    
                    {couleurs.length > 0 ? (
                      couleurs.map((couleur) => (
                        <button key={couleur} className={boutonStyle} disabled={capacite.energieManquante > 0} onClick={() => onMana(rang, couleur)}>
                          {formaterDescription(`{${couleur}}`)}
                        </button>
                      ))
                    ) : (
                      /* Si aucune couleur spécifique n'est tirée, affiche l'icône Engager {T} */
                      <button className={boutonStyle} disabled={capacite.energieManquante > 0} onClick={() => onMana(rang, null)}>
                        {formaterDescription('{T}')}
                      </button>
                    )}
                  </div>
                )
              })}

              {/* Capacités activées & loyauté */}
              {capacitesAutres.map((capacite) => (
                <button
                  key={capacite.indice}
                  className={boutonStyle}
                  disabled={!capacite.supportee || capacite.manaManquant > 0 || capacite.energieManquante > 0}
                  title={capacite.raison ? `Non géré : ${capacite.raison}` : undefined}
                  onClick={() => onActiver(capacite.indice)}
                >
                  Activer : {formaterDescription(capacite.texteAffiche)}
                  {!capacite.supportee && <> (non géré : {formaterDescription(capacite.raison)})</>}
                  {capacite.supportee && formaterManque(capacite.manaManquant, capacite.energieManquante)}
                </button>
              ))}

              {/* Équipage */}
              {forceEquipage !== null && (
                <button className={boutonStyle} onClick={() => onPiloter(forceEquipage)}>
                  Piloter (équipage {forceEquipage})
                </button>
              )}

              {/* Message si aucune action directe */}
              {aAucuneActionSurLeChamp && (
                <div className="italic opacity-80 text-sm">
                  Aucune action à cette étape : l'attaque se déclare à l'étape des attaquants.
                </div>
              )}
            </div>
          )}
        </div>
      </div>
    </ModalComponent>
  )
}

export default MenuCarteComponent