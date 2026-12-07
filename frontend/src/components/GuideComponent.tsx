import type { Evenement, Partie } from "../interfaces/Partie"

interface GuideProps {
  partie: Partie
  journal: Evenement[]
  pause: boolean
  onAllerAuCombat: () => void
  onTerminerLeTour: () => void
  onResoudre: () => void
}

const bouton = 'rounded-full border border-[#d8c27c] bg-[#d8c27c] px-3 py-0.5 text-sm font-bold text-[#10241c] hover:bg-[#e4d194] disabled:opacity-40'

// ce que le joueur peut ou doit faire maintenant, en une ou deux phrases
function consigne(partie: Partie, journal: Evenement[]): string {
  const attendu = partie.joueurs[partie.joueurAttendu]
  if (partie.partieTerminee) {
    return partie.vainqueur >= 0 ? `Partie terminée : ${partie.joueurs[partie.vainqueur].nom} gagne.` : 'Partie terminée : partie nulle.'
  }
  if (partie.choixEnAttente) return `${attendu.nom}, une décision est attendue (fenêtre au centre de l'écran).`
  if (partie.declaration === 'attaquants') return `${attendu.nom}, cliquez sur les créatures avec lesquelles vous attaquez, puis validez (ou n'attaquez pas).`
  if (partie.declaration === 'bloqueurs') return `${attendu.nom}, pour bloquer : cliquez une de vos créatures, puis l'attaquant qu'elle bloque. Validez ensuite (ou ne bloquez pas).`
  if (partie.pile.length > 0) return 'Un sort ou une capacité attend sur la pile. Cliquez « Résoudre » pour le faire jouer.'
  if (partie.etape === 'principale1' || partie.etape === 'principale2') {
    const conseils: string[] = []
    const dernierePioche = [...journal].reverse().find((e) => e.regle === 'piocher' && e.parametres.joueur === partie.joueurAttendu)
    if (partie.etape === 'principale1' && dernierePioche && dernierePioche.id > (journal.find((e) => e.regle === 'debut_etape' && e.parametres.etape === 2 && e.parametres.tour === partie.tour)?.id ?? 0)) {
      conseils.push(dernierePioche.texte)
    }
    if (attendu.terrainsJoues === 0 && attendu.main.some((c) => c.estTerrain)) conseils.push("Vous n'avez pas encore posé de terrain ce tour-ci : cliquez-en un dans votre main.")
    conseils.push('Cliquez une carte de votre main pour la jouer ou la lancer, et vos terrains en jeu pour obtenir du mana.')
    return `${attendu.nom}, c'est votre ${partie.etape === 'principale1' ? 'première' : 'seconde'} phase principale. ${conseils.join(' ')}`
  }
  return 'Passage automatique…'
}

function GuideComponent({ partie, journal, pause, onAllerAuCombat, onTerminerLeTour, onResoudre }: GuideProps) {
  const principale = (partie.etape === 'principale1' || partie.etape === 'principale2') && partie.pile.length === 0
  const libre = !partie.partieTerminee && partie.choixEnAttente === null && partie.declaration === 'aucune'

  return (
    <div className="flex shrink-0 flex-wrap items-center gap-2 rounded-lg border border-[#d8c27c] bg-[#2a4d3f] px-3 py-1">
      <span className="min-w-[18rem] flex-1 text-sm font-bold">{consigne(partie, journal)}</span>
      {libre && partie.pile.length > 0 && pause && <button className={bouton} onClick={onResoudre}>Résoudre</button>}
      {libre && principale && partie.etape === 'principale1' && <button className={bouton} onClick={onAllerAuCombat}>Aller au combat</button>}
      {libre && principale && <button className={bouton} onClick={onTerminerLeTour}>Terminer le tour</button>}
    </div>
  )
}

export default GuideComponent
