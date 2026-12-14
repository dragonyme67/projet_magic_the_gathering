import { useState } from "react"
import type { Attaque, CarteEnJeu, Partie } from "../interfaces/Partie"
import CarteJeuComponent from "./CarteJeuComponent"
import ModalComponent from "./ModalComponent"

interface RepartitionProps {
  partie: Partie
  attaque: Attaque
  onValider: (quantites: number[]) => void
}

const bouton = 'rounded-lg border border-[#d8c27c]/60 bg-[#41705b] px-3 py-1 font-bold hover:bg-[#53876f] disabled:opacity-40'

// dégâts qui suffisent à tuer le bloqueur (endurance moins dégâts déjà marqués)
function letal(carte: CarteEnJeu): number {
  return Math.max(0, Number(carte.endurance) - carte.degats)
}

// proposition de départ : dégâts mortels à chaque bloqueur dans l'ordre, le reste au dernier (au joueur avec piétinement)
function proposition(bloqueurs: CarteEnJeu[], force: number, pietinement: boolean): number[] {
  let reste = force
  const quantites = bloqueurs.map((b) => {
    const n = Math.min(reste, letal(b))
    reste -= n
    return n
  })
  if (!pietinement && quantites.length > 0) quantites[quantites.length - 1] += reste
  return quantites
}

// 510.1c : l'attaquant bloqué par plusieurs créatures répartit toute sa force entre elles
function RepartitionComponent({ partie, attaque, onValider }: RepartitionProps) {
  const champ = partie.joueurs.flatMap((j) => j.champ_de_bataille)
  const attaquant = champ.find((c) => c.id === attaque.attaquant)
  const bloqueurs = attaque.bloqueurs
    .map((id) => champ.find((c) => c.id === id))
    .filter((c): c is CarteEnJeu => c !== undefined)
  const force = Number(attaquant?.force ?? 0)
  const [quantites, setQuantites] = useState<number[]>(() => proposition(bloqueurs, force, attaque.pietinement))

  const total = quantites.reduce((somme, n) => somme + n, 0)
  const surplus = force - total
  const valide = attaque.pietinement ? surplus >= 0 : surplus === 0

  function changer(rang: number, delta: number) {
    setQuantites(quantites.map((n, i) => (i === rang ? Math.max(0, n + delta) : n)))
  }

  // une quantité par bloqueur d'origine, 0 pour ceux qui ont quitté le jeu
  function valider() {
    onValider(attaque.bloqueurs.map((id) => {
      const rang = bloqueurs.findIndex((b) => b.id === id)
      return rang >= 0 ? quantites[rang] : 0
    }))
  }

  return (
    <ModalComponent titre={`Répartir les dégâts de ${attaquant?.nom ?? 'l\'attaquant'} (force ${force})`}>
      <p className="mb-3 text-sm">
        Répartissez toute la force entre les bloqueurs.
        {attaque.pietinement && ` Piétinement : le surplus va à ${attaque.cible.nom ?? 'la cible attaquée'}, si chaque bloqueur reçoit des dégâts mortels.`}
      </p>
      <div className="mb-3 flex flex-wrap gap-4">
        {bloqueurs.map((bloqueur, rang) => (
          <div key={bloqueur.id} className="flex w-36 flex-col items-center gap-1">
            <div className="h-44"><CarteJeuComponent carte={bloqueur} /></div>
            <div className="text-xs opacity-80">mortel : {letal(bloqueur)}</div>
            <div className="flex items-center gap-2">
              <button className={bouton} disabled={quantites[rang] === 0} onClick={() => changer(rang, -1)}>−</button>
              <span className="w-6 text-center text-lg font-bold">{quantites[rang]}</span>
              <button className={bouton} disabled={surplus <= 0} onClick={() => changer(rang, 1)}>+</button>
            </div>
          </div>
        ))}
      </div>
      <p className="mb-3 text-sm">
        Réparti : {total} / {force}
        {attaque.pietinement && surplus > 0 && ` — ${surplus} à ${attaque.cible.nom ?? 'la cible attaquée'}`}
      </p>
      <button className={bouton} disabled={!valide} onClick={valider}>Valider</button>
    </ModalComponent>
  )
}

export default RepartitionComponent
