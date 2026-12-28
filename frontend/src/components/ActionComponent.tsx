import type { Cible, Evenement, Partie } from "../interfaces/Partie"
import PanneauComponent from "./PanneauComponent"

interface ActionProps {
  partie: Partie
  journal: Evenement[]
  pause: boolean
  nbAttaquants: number
  nbBlocages: number
  cibleAttaque: string
  onCibleAttaque: (valeur: string) => void
  adversaires: Cible[]
  onPhaseSuivante: () => void
  onResoudre: () => void
  onValiderAttaquants: () => void
  onValiderBlocages: () => void
}

const bouton = 'cursor-pointer self-center rounded-full border border-[#d8c27c] bg-[#d8c27c] px-4 py-1 font-bold text-[#10241c] hover:bg-[#e4d194]'

function conseil(partie: Partie, journal: Evenement[]): string {
  const attendu = partie.joueurs[partie.joueurAttendu]
  if (partie.partieTerminee) {
    return partie.vainqueur >= 0 ? `${partie.joueurs[partie.vainqueur].nom} gagne la partie.` : 'Partie nulle.'
  }
  if (partie.choixEnAttente) return 'Une décision est attendue.'
  if (partie.declaration === 'attaquants') return `${attendu.nom} : cliquez les créatures qui attaquent.`
  if (partie.declaration === 'bloqueurs') return `${attendu.nom} : cliquez votre bloqueur, puis l'attaquant qu'il bloque. Recliquez-le pour l'enlever.`
  if (partie.pile.length > 0) return 'Un sort attend sur la pile.'
  if (partie.etape !== 'principale1' && partie.etape !== 'principale2') return ''

  const phrases = [`${attendu.nom} : phase principale.`]
  const pioche = [...journal].reverse().find((e) => e.regle === 'piocher' && e.parametres.joueur === partie.joueurAttendu)
  const debutDePioche = journal.find((e) => e.regle === 'debut_etape' && e.parametres.etape === 2 && e.parametres.tour === partie.tour)
  if (partie.etape === 'principale1' && pioche && debutDePioche && pioche.id > debutDePioche.id) phrases.push(pioche.texte)
  if (attendu.terrainsJoues === 0 && attendu.main.some((c) => c.estTerrain)) phrases.push('Posez un terrain.')
  return phrases.join(' ')
}

function tourDe(nom: string): string {
  return /^[aeiouyàâéèêëîïôùû]/i.test(nom) ? `Tour d'${nom}` : `Tour de ${nom}`
}

function ActionComponent(props: ActionProps) {
  const { partie } = props
  const principale = (partie.etape === 'principale1' || partie.etape === 'principale2') && partie.pile.length === 0
  const libre = !partie.partieTerminee && partie.choixEnAttente === null

  return (
    <PanneauComponent titre={partie.partieTerminee ? 'Partie terminée' : tourDe(partie.joueurs[partie.joueurActif].nom)} accent className="min-h-28 shrink-0">
      <p className="w-full text-sm">{conseil(partie, props.journal)}</p>
      {libre && partie.declaration === 'attaquants' && (
        <>
          {props.adversaires.length > 0 && <select className="max-w-full self-center rounded border border-[#cfe0d0]/40 bg-[#10241c] px-1 text-sm" value={props.cibleAttaque} onChange={(e) => props.onCibleAttaque(e.target.value)}>
            <option value="joueur">Attaquer le joueur</option>
            {props.adversaires.map((c) => <option key={c.id} value={`objet:${c.id}`}>Attaquer {c.nom}</option>)}
          </select>}
          <button className={bouton} onClick={props.onValiderAttaquants}>{props.nbAttaquants === 0 ? "Ne pas attaquer" : `Attaquer (${props.nbAttaquants})`}</button>
        </>
      )}
      {libre && partie.declaration === 'bloqueurs' && (
        <button className={bouton} onClick={props.onValiderBlocages}>{props.nbBlocages === 0 ? 'Ne pas bloquer' : `Bloquer (${props.nbBlocages})`}</button>
      )}
      {libre && partie.declaration === 'aucune' && partie.pile.length > 0 && props.pause && <button className={bouton} onClick={props.onResoudre}>Résoudre</button>}
      {libre && principale && <button className={bouton} onClick={props.onPhaseSuivante}>Terminer la phase</button>}
    </PanneauComponent>
  )
}

export default ActionComponent
