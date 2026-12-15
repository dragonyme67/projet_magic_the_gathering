import type { ReactNode } from "react"

interface PanneauProps {
  titre: string
  accent?: boolean     // panneau où le joueur doit agir
  className?: string
  children: ReactNode
}

// un bloc encadré de la colonne de droite : bandeau de titre, puis contenu
function PanneauComponent({ titre, accent = false, className = '', children }: PanneauProps) {
  const cadre = accent ? 'border-[#d8c27c] bg-[#35604e]' : 'border-[#cfe0d0]/35 bg-[#1b382d]'
  const bandeau = accent ? 'bg-[#d8c27c] text-[#10241c]' : 'border-b border-[#cfe0d0]/25 bg-[#10241c] text-[#e4d194]'
  return (
    <section className={`flex flex-col overflow-hidden rounded-lg border shadow-md ${cadre} ${className}`}>
      <h3 className={`shrink-0 px-2 py-1 font-titre text-base font-bold ${bandeau}`}>
        {titre}
      </h3>
      <div className="flex min-h-0 flex-1 flex-col gap-1 p-2">{children}</div>
    </section>
  )
}

export default PanneauComponent
