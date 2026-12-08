import type { CarteEnJeu } from "../interfaces/Partie"
import CarteJeuComponent from "./CarteJeuComponent"

const DOS = "https://media.wizards.com/2022/images/daily/en_7C0yERSDK6.png"

// Style unifié pour le badge de comptage des deux composants
const badgeStyle = "absolute inset-x-0 bottom-2 mx-auto w-fit min-w-8 rounded-full bg-[#2a4d3f]/90 px-2 py-0.5 text-center font-titre text-xs font-bold text-[#e4d194] ring-1 ring-[#d8c27c]/50 shadow-md"

// 1. Zone face visible (Cimetière / Exil) : Cliquable pour inspecter
function PaquetVisibleComponent({ nom, cartes, onOuvrir }: { nom: string; cartes: CarteEnJeu[]; onOuvrir: () => void }) {
  const dessus = cartes[cartes.length - 1]
  const nombre = cartes.length

  return (
    <div className="flex h-full min-h-0 w-full flex-col items-center gap-1 overflow-hidden">
      <span className="text-sm font-semibold">{nom}</span>
      <div className="relative flex-1 min-h-0 w-full cursor-pointer flex items-center justify-center" onClick={onOuvrir}>
        {dessus ? (
          <CarteJeuComponent carte={dessus} />
        ) : (
          <div className="flex h-full w-full items-center justify-center rounded-xl border border-dashed border-[#cfe0d0]/35 text-xs italic opacity-60">
            vide
          </div>
        )}
        <span className={badgeStyle}>{nombre}</span>
      </div>
    </div>
  )
}

// 2. Zone face cachée (Pioche / Bibliothèque) : Affichage passif
function PiocheComponent({ nombre }: { nombre: number }) {
  return (
    <div className="flex h-full min-h-0 w-full flex-col items-center gap-1 overflow-hidden">
      <span className="text-sm font-semibold">Pioche</span>
      <div className="relative flex-1 min-h-0 w-full flex items-center justify-center">
        <img
          src={DOS}
          alt={`${nombre} cartes dans la pioche`}
          className="block h-full object-contain rounded-xl"
        />
        <span className={badgeStyle}>{nombre}</span>
      </div>
    </div>
  )
}

export { PaquetVisibleComponent, PiocheComponent }