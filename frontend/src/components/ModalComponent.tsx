import type { ReactNode } from "react"

interface ModalProps {
  titre: string
  onFermer?: () => void
  children: ReactNode
}

function ModalComponent({ titre, onFermer, children }: ModalProps) {
  return (
    <div className="fixed inset-0 z-40 flex items-center justify-center bg-[#10241c]/70 p-4">
      <div className="max-h-full w-full max-w-4xl overflow-auto rounded-xl border-2 border-[#d8c27c]/70 bg-[#2a4d3f] p-4 text-[#f2efe4] shadow-2xl">
        <div className="mb-3 flex items-center justify-between gap-4">
          <h2 className="font-titre text-xl font-bold text-[#e4d194]">{titre}</h2>
          {onFermer && (
            <button className="rounded-full border border-[#cfe0d0]/40 px-3 py-0.5 hover:bg-[#41705b]" onClick={onFermer}>
              Fermer
            </button>
          )}
        </div>
        {children}
      </div>
    </div>
  )
}

export default ModalComponent
