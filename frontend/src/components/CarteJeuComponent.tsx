import { useState } from "react"
import { createPortal } from "react-dom"
import type { CarteEnJeu } from "../interfaces/Partie"
import formaterDescription from "../utils/formaterDescription"

interface CarteJeuProps {
  carte: CarteEnJeu
  onClick?: () => void
  selectionnee?: boolean
  dos?: boolean
  etiquette?: string
}

const DOS = "https://media.wizards.com/2022/images/daily/en_7C0yERSDK6.png"

function CarteJeuComponent({ carte, onClick, selectionnee, dos, etiquette }: CarteJeuProps) {
  const [survolee, setSurvolee] = useState(false)
  const compteurs = Object.entries(carte.compteurs).filter(([, quantite]) => quantite !== 0)
  const estCreature = carte.estCreature || carte.force !== ''

  return (
    <>
      <div 
        className={`relative flex h-full min-h-0 min-w-0 items-center justify-center transition-all duration-200 ${
          survolee ? 'z-30 scale-110' : 'z-0'
        }`}
      >
        <img
          src={dos ? DOS : carte.image}
          alt={dos ? 'Carte cachée' : carte.nom}
          onClick={onClick}
          onMouseEnter={() => setSurvolee(true)}
          onMouseLeave={() => setSurvolee(false)}
          className={`block max-h-full max-w-full rounded-xl transition-all duration-150 ${onClick ? 'cursor-pointer' : ''}
            ${carte.engage ? 'rotate-6 opacity-70 grayscale-[40%]' : ''}
            ${selectionnee ? 'ring-4 ring-[#e4d194]' : ''}
            ${survolee ? 'brightness-110 shadow-[0_0_15px_rgba(255,255,255,0.6)] ring-2 ring-white/80' : ''}`}
        />
        {!dos && (
          <div className="pointer-events-none absolute inset-x-0 bottom-1 flex flex-wrap items-center justify-center gap-1 text-xs font-bold z-10">
            {estCreature && carte.force !== '' && (
              <span className="rounded bg-[#10241c]/85 px-1 text-[#f2efe4]">{carte.force}/{carte.endurance}</span>
            )}
            {carte.degats > 0 && <span className="rounded bg-[#a63d2f] px-1 text-white">-{carte.degats}</span>}
            {compteurs.map(([nom, quantite]) => (
              <span key={nom} className="rounded bg-[#e4d194] px-1 text-[#35281a]">{nom === 'loyaute' ? `loyauté ${quantite}` : `${quantite} ${nom}`}</span>
            ))}
            {carte.malDInvocation && <span className="rounded bg-[#4a6fa5] px-1 text-white" title="Mal d'invocation : ne peut ni attaquer ni utiliser {T} ce tour, mais peut bloquer">arrivée ce tour</span>}
            {carte.jeton && <span className="rounded bg-[#41705b] px-1 text-white">jeton</span>}
            {carte.attacheA >= 0 && <span className="rounded bg-[#6b4b32] px-1 text-white">attaché</span>}
            {etiquette && <span className="rounded bg-[#d8c27c] px-1 text-[#35281a]">{etiquette}</span>}
          </div>
        )}
      </div>

      {survolee && !dos && createPortal(
        <div className="pointer-events-none fixed inset-0 z-[99999] flex items-center justify-center gap-4 bg-[#10241c]/75 backdrop-blur-[1px]">
          <img src={carte.image} alt={carte.nom} className="w-64 rounded-xl shadow-2xl ring-1 ring-white/20" />
          <div className="w-72 rotate-1 rounded-[3px_8px_4px_9px] border-2 border-[#6b4b32] bg-[#eee2c3] p-4 text-sm leading-relaxed text-[#35281a] shadow-[5px_5px_0_rgba(0,0,0,0.45)]">
            <p className="mb-1 border-b-2 border-dashed border-[#6b4b32]/50 pb-1 font-titre text-lg font-bold text-[#4a2f18]">{carte.nom}</p>
            <p className="mb-2 text-xs italic">{formaterDescription(carte.typeAffiche)} {formaterDescription(carte.mana)}</p>
            <p className="whitespace-pre-line">{formaterDescription(carte.description)}</p>
            {carte.estTerrain && carte.engage && (
              <p className="mt-2 border-t-2 border-dashed border-[#6b4b32]/50 pt-1 text-xs italic">
                Terrain engagé : il se dégagera à la prochaine étape de dégagement de son contrôleur.
              </p>
            )}
          </div>
        </div>,
        document.body
      )}
    </>
  )
}

export default CarteJeuComponent