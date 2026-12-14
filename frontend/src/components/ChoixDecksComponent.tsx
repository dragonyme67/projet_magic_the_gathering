import { useEffect, useState } from "react"

import { importerDeck, listerDecks } from "../api"
import type { DeckResume } from "../interfaces/Deck"
import formaterDescription from "../utils/formaterDescription"
import ModalComponent from "./ModalComponent"

interface ChoixDecksProps {
  joueurs: string[]
  onLancer: (decks: string[]) => void
  onFermer: () => void
}

const CLE_DERNIER_CHOIX = 'decks-choisis'
const PAR_DEFAUT = ['deck_1', 'deck_2']

const bouton = 'rounded-full border border-[#d8c27c]/60 bg-[#2a4d3f]/80 px-4 py-1 font-bold text-[#e4d194] hover:bg-[#41705b] disabled:opacity-40'
const champ = 'rounded-lg border border-[#cfe0d0]/30 bg-[#10241c]/60 px-2 py-1 text-[#f2efe4]'

function dernierChoix(): string[] {
  try {
    const choix = JSON.parse(localStorage.getItem(CLE_DERNIER_CHOIX) ?? '')
    if (Array.isArray(choix) && choix.length === PAR_DEFAUT.length) return choix
  } catch {
    // rien de gardé
  }
  return PAR_DEFAUT
}

function ChoixDecksComponent({ joueurs, onLancer, onFermer }: ChoixDecksProps) {
  const [decks, setDecks] = useState<DeckResume[]>([])
  const [choix, setChoix] = useState<string[]>(dernierChoix)
  const [erreur, setErreur] = useState<string | null>(null)
  const [nom, setNom] = useState('')
  const [contenu, setContenu] = useState('')
  const [importEnCours, setImportEnCours] = useState(false)
  const [importe, setImporte] = useState<string | null>(null)

  useEffect(() => {
    listerDecks().then(setDecks).catch((e: Error) => setErreur(e.message))
  }, [])

  // un deck gardé puis supprimé : on revient au deck par défaut
  const choixValides = choix.map((id, i) => decks.some((d) => d.id === id) ? id : PAR_DEFAUT[i])

  function choisir(joueur: number, id: string) {
    setChoix(choixValides.map((ancien, i) => i === joueur ? id : ancien))
  }

  function lancer() {
    localStorage.setItem(CLE_DERNIER_CHOIX, JSON.stringify(choixValides))
    onLancer(choixValides)
  }

  async function lireFichier(fichier: File | undefined) {
    if (!fichier) return
    setContenu(await fichier.text())
    if (!nom) setNom(fichier.name.replace(/\.[^.]+$/, ''))
  }

  async function importer() {
    setImportEnCours(true)
    setErreur(null)
    setImporte(null)
    try {
      const deck = await importerDeck(nom, contenu)
      setDecks(await listerDecks())
      setChoix([deck.id, choixValides[1]])
      setImporte(`« ${deck.nom} » importé (${deck.nombre} cartes) et choisi pour ${joueurs[0]}.`)
      setNom('')
      setContenu('')
    } catch (e) {
      setErreur((e as Error).message)
    } finally {
      setImportEnCours(false)
    }
  }

  function resume(id: string) {
    const deck = decks.find((d) => d.id === id)
    if (!deck) return null
    return (
      <span className="flex items-center gap-2 text-xs opacity-80">
        {deck.couleurs.length > 0 ? formaterDescription(deck.couleurs.map((c) => `{${c}}`).join('')) : 'incolore'}
        <span>{deck.nombre} cartes{deck.importe ? ' · importé' : ''}</span>
      </span>
    )
  }

  return (
    <ModalComponent titre="Nouvelle partie" onFermer={onFermer}>
      <div className="flex flex-col gap-4">
        <section className="grid gap-3 sm:grid-cols-2">
          {joueurs.map((joueur, i) => (
            <label key={joueur} className="flex flex-col gap-1 rounded-xl border border-[#cfe0d0]/25 bg-[#10241c]/30 p-3">
              <span className="font-bold">Deck de {joueur}</span>
              <select className={champ} value={choixValides[i]} onChange={(e) => choisir(i, e.target.value)}>
                {decks.map((deck) => (
                  <option key={deck.id} value={deck.id}>{deck.nom}</option>
                ))}
              </select>
              {resume(choixValides[i])}
            </label>
          ))}
        </section>

        <div className="flex justify-end">
          <button className={bouton} onClick={lancer} disabled={decks.length === 0}>Lancer la partie</button>
        </div>

        <details className="rounded-xl border border-[#cfe0d0]/25 bg-[#10241c]/30 p-3">
          <summary className="cursor-pointer font-bold">Importer un deck</summary>
          <div className="mt-3 flex flex-col gap-2 text-sm">
            <p className="opacity-80">
              Colle la liste exportée depuis Arena, Moxfield, Archidekt… (une ligne par carte : « 4 Thriving Ibex »,
              noms anglais ou français, cartes de Kaladesh), ou choisis un fichier <code>.txt</code> ou un deck <code>.json</code> du projet.
              La réserve (après « Sideboard ») est ignorée.
            </p>
            <div className="flex flex-wrap items-center gap-2">
              <input className={`${champ} flex-1`} placeholder="Nom du deck" value={nom} maxLength={60} onChange={(e) => setNom(e.target.value)} />
              <input type="file" accept=".txt,.dec,.json,text/plain,application/json" className="text-xs"
                onChange={(e) => { void lireFichier(e.target.files?.[0]); e.target.value = '' }} />
            </div>
            <textarea className={`${champ} h-40 font-mono text-xs`} placeholder={'4 Thriving Ibex\n3 Wild Wanderer\n2 Garde de la foire\n9 Forest\n8 Plains'}
              value={contenu} onChange={(e) => setContenu(e.target.value)} />
            <div className="flex justify-end">
              <button className={bouton} onClick={() => void importer()} disabled={importEnCours || !nom.trim() || !contenu.trim()}>
                {importEnCours ? 'Import…' : 'Importer'}
              </button>
            </div>
          </div>
        </details>

        {importe && <p className="rounded-lg bg-[#41705b]/60 p-2 text-sm">{importe}</p>}
        {erreur && <p className="rounded-lg bg-[#8b2e2e]/70 p-2 text-sm">{erreur}</p>}
      </div>
    </ModalComponent>
  )
}

export default ChoixDecksComponent
