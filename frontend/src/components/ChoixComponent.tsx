import { useState } from "react"
import type { ChoixEnAttente, Partie } from "../interfaces/Partie"
import CarteJeuComponent from "./CarteJeuComponent"
import ModalComponent from "./ModalComponent"
import formaterDescription from "../utils/formaterDescription"

interface ChoixProps {
  partie: Partie
  choix: ChoixEnAttente
  onChoisir: (ids: number[]) => void
}

const TITRES: Record<ChoixEnAttente['genre'], string> = {
  defausse: 'Choisir les cartes à défausser',
  surveillance: 'Surveillance : cartes à mettre au fond de la bibliothèque (les autres restent dessus)',
  oui_non: 'Voulez-vous le faire ?',
  mode: 'Choisir une option',
  ordre: "Choisir l'ordre de mise sur la pile (le premier choisi se résoudra en dernier)",
  legende: 'Règle des légendes : choisir la légende à garder',
  fond: 'Mulligan : choisir les cartes à remettre sous la bibliothèque',
}

const bouton = 'rounded-lg border border-[#d8c27c]/60 bg-[#41705b] px-4 py-1 font-bold hover:bg-[#53876f] disabled:opacity-40'

function ChoixComponent({ partie, choix, onChoisir }: ChoixProps) {
  const [choisis, setChoisis] = useState<number[]>([])
  const joueur = partie.joueurs[choix.joueur].nom
  const source = partie.joueurs.flatMap((j) => [...j.champ_de_bataille, ...j.main]).find((c) => c.id === choix.source)

  function basculer(id: number) {
    setChoisis(choisis.includes(id) ? choisis.filter((c) => c !== id) : [...choisis, id])
  }

  const cartes = choix.cartes.length > 0
  const nombreOk = choisis.length >= choix.min && choisis.length <= choix.max

  return (
    <ModalComponent titre={`${joueur} : ${TITRES[choix.genre]}`}>
      {source && (
        <div className="mb-3 text-sm">
          <div className="font-bold">{source.nom}</div>
          {(choix.genre === 'oui_non' || choix.genre === 'mode') && <div className="whitespace-pre-line opacity-80">{formaterDescription(source.description)}</div>}
        </div>
      )}
      {choix.genre === 'oui_non' && (
        <div className="flex gap-3">
          <button className={bouton} onClick={() => onChoisir([1])}>Oui</button>
          <button className={bouton} onClick={() => onChoisir([0])}>Non</button>
        </div>
      )}
      {choix.genre === 'mode' && (
        <div className="flex gap-3">
          {source?.description.includes('Fabricate') ? (
            <>
              <button className={bouton} onClick={() => onChoisir([0])}>Mettre des compteurs +1/+1</button>
              <button className={bouton} onClick={() => onChoisir([1])}>Créer des jetons Servo</button>
            </>
          ) : choix.options.map((option) => (
            <button key={option} className={bouton} onClick={() => onChoisir([option])}>Option {option + 1}</button>
          ))}
        </div>
      )}
      {cartes && (
        <>
          <div className="mb-2 text-sm">Choisissez de {choix.min} à {choix.max} carte(s) : {choisis.length} choisie(s).</div>
          <div className="mb-3 grid grid-cols-6 gap-2">
            {choix.cartes.map((carte) => (
              <div key={carte.id} className="h-48">
                <CarteJeuComponent carte={carte} selectionnee={choisis.includes(carte.id)} onClick={() => basculer(carte.id)} />
              </div>
            ))}
          </div>
        </>
      )}
      {choix.genre === 'ordre' && (
        <>
          <ol className="mb-3 flex flex-col gap-1">
            {choix.options.map((option) => {
              const d = partie.declencheursEnAttente[option]
              const rang = choisis.indexOf(option)
              return (
                <li key={option}>
                  <button className={`w-full rounded-lg border px-3 py-1 text-left ${rang >= 0 ? 'border-[#e4d194] bg-[#d8c27c] text-[#10241c]' : 'border-[#cfe0d0]/40 bg-[#41705b]'}`} onClick={() => basculer(option)}>
                    {rang >= 0 ? `${rang + 1}. ` : ''}{d ? `${d.source.nom} — ${d.texte}` : `Déclencheur ${option}`}
                  </button>
                </li>
              )
            })}
          </ol>
        </>
      )}
      {choix.genre !== 'oui_non' && choix.genre !== 'mode' && (
        <button className={bouton} disabled={!nombreOk} onClick={() => onChoisir(choisis)}>Confirmer</button>
      )}
    </ModalComponent>
  )
}

export default ChoixComponent
