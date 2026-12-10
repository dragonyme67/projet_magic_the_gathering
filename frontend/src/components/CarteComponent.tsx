import type { Carte } from "../interfaces/Carte"
import { useEffect, useState } from "react"
import { createPortal } from "react-dom"
import formaterDescription from '../utils/formaterDescription'

function CarteComponent({ nom, image, description }: Carte) {
  const [survolee, setSurvolee] = useState(false)
  const [epinglee, setEpinglee] = useState(false)

  useEffect(() => {
    if (!epinglee) return
    const fermer = (e: KeyboardEvent) => { if (e.key === 'Escape') setEpinglee(false) }
    window.addEventListener('keydown', fermer)
    return () => window.removeEventListener('keydown', fermer)
  }, [epinglee])

  return (
    <>
      <div
        className={`relative flex h-full min-h-0 min-w-0 items-center justify-center overflow-visible transition-all duration-200 ${survolee ? 'z-30 scale-110' : 'z-0'
          }`}
      >
        <img
          src={image}
          alt={nom}
          onClick={() => setEpinglee(true)}
          onMouseEnter={() => setSurvolee(true)}
          onMouseLeave={() => setSurvolee(false)}
          onFocus={() => setSurvolee(true)}
          onBlur={() => setSurvolee(false)}
          className={`block h-full cursor-pointer rounded-2xl object-contain transition-all duration-150 ${survolee ? 'brightness-110 saturate-125 shadow-[0_0_15px_rgba(255,255,255,0.6)] ring-2 ring-white/80' : ''
            }`}
        />
      </div>

      {(survolee || epinglee) && createPortal(
        <div
          onClick={() => setEpinglee(false)}
          className={`${epinglee ? '' : 'pointer-events-none'} fixed inset-0 z-[99999] flex items-center justify-center gap-4 bg-[#10241c]/75 backdrop-blur-[1px]`}
        >
          <img
            src={image}
            alt={nom}
            className="w-64 rounded-xl shadow-2xl ring-1 ring-white/20"
          />
          <div className="w-72 rotate-1 rounded-[3px_8px_4px_9px] border-2 border-[#6b4b32] bg-[#eee2c3] p-4 text-sm leading-relaxed text-[#35281a] shadow-[5px_5px_0_rgba(0,0,0,0.45)]">
            <p className="mb-1 border-b-2 border-dashed border-[#6b4b32]/50 pb-1 font-titre text-lg font-bold text-[#4a2f18]">
              {nom}
            </p>
            <div className="whitespace-pre-line">
              {formaterDescription(description)}
            </div>
          </div>
        </div>,
        document.body
      )}
    </>
  )
}

export default CarteComponent