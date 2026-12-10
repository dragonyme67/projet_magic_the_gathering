import { useEffect, useMemo, useState } from 'react'
import type { CarteCatalogue } from "../interfaces/Carte"
import CarteComponent from '../components/CarteComponent';
import { filtrerParNom, nomDe, trierCatalogue, type Langue, type Tri } from '../utils/trierCatalogue'

const TRIS: { valeur: Tri, libelle: string }[] = [
  { valeur: 'az', libelle: 'A → Z' },
  { valeur: 'za', libelle: 'Z → A' },
  { valeur: 'type', libelle: 'Type' },
  { valeur: 'cout', libelle: 'Coût' },
  { valeur: 'couleur', libelle: 'Couleur' },
  { valeur: 'set', libelle: 'Set' },
  { valeur: 'id', libelle: 'Id ↑' },
]

const LANGUES: { valeur: Langue, libelle: string }[] = [
  { valeur: 'fr', libelle: 'Français' },
  { valeur: 'en', libelle: 'English' },
]

const bouton = 'rounded-full border border-[#d8c27c]/60 px-3 py-1 text-sm font-bold'
const boutonActif = `${bouton} bg-[#d8c27c] text-[#10241c]`
const boutonInactif = `${bouton} bg-[#2a4d3f]/80 text-[#e4d194] hover:bg-[#41705b] cursor-pointer`

function Catalogue() {

    const [cartes, setCartes] = useState<CarteCatalogue[]>([])
    const [erreur, setErreur] = useState<string | null>(null)
    const [chargement, setChargement] = useState(true)
    const [tri, setTri] = useState<Tri>('az')
    const [langue, setLangue] = useState<Langue>('fr')
    const [recherche, setRecherche] = useState('')

    useEffect(() => {
    fetch('/api/cartes/catalogue')
      .then((response) => {
        if (!response.ok) {
          throw new Error(`Erreur HTTP : ${response.status}`)
        }
        return response.json()
      })
      .then((data: CarteCatalogue[]) => {
        setCartes(data)
      })
      .catch((error: Error) => {
        setErreur(error.message)
      })
      .finally(() => {
        setChargement(false)
      })
    }, [])

    const trouvees = useMemo(() => filtrerParNom(cartes, recherche), [cartes, recherche])
    const groupes = useMemo(() => trierCatalogue(trouvees, tri, langue), [trouvees, tri, langue])

    return (
    <div className="flex flex-col h-full">
      <h1 className="text-4xl font-bold text-center my-4">Magic the Gathering - Catalogue</h1>

      <div className="flex flex-wrap items-center justify-center gap-6 mb-4 px-4">
        <input
          type="search"
          value={recherche}
          onChange={(e) => setRecherche(e.target.value)}
          placeholder="Rechercher une carte…"
          aria-label="Rechercher une carte par son nom"
          className="w-64 rounded-full border border-[#d8c27c]/60 bg-white/80 px-4 py-1 text-[#10241c] placeholder:text-[#10241c]/50 focus:outline-none focus:ring-2 focus:ring-[#d8c27c]"
        />
        <div className="flex flex-wrap items-center gap-2">
          <span className="font-bold">Trier :</span>
          {TRIS.map(({ valeur, libelle }) => (
            <button key={valeur} className={tri === valeur ? boutonActif : boutonInactif} aria-pressed={tri === valeur} onClick={() => setTri(valeur)}>
              {libelle}
            </button>
          ))}
        </div>
        <div className="flex items-center gap-2">
          <span className="font-bold">Langue :</span>
          {LANGUES.map(({ valeur, libelle }) => (
            <button key={valeur} className={langue === valeur ? boutonActif : boutonInactif} aria-pressed={langue === valeur} onClick={() => setLangue(valeur)}>
              {libelle}
            </button>
          ))}
        </div>
      </div>

      {chargement && <p>Chargement des cartes...</p>}
      {erreur && <p>Erreur : {erreur}</p>}

      {!chargement && !erreur && cartes.length === 0 && (
          <p>Aucune carte.</p>
      )}
      {!chargement && !erreur && cartes.length > 0 && trouvees.length === 0 && (
          <p className="text-center">Aucune carte ne correspond à « {recherche} ».</p>
      )}

      <div className="h-full min-h-0 overflow-y-auto">
        {groupes.map((groupe) => (
          <section key={groupe.titre} className="mb-6">
            {groupe.titre && (
              <h2 className="sticky top-0 z-10 mb-2 bg-green-200/90 px-2 py-1 text-2xl font-bold">
                {groupe.titre} <span className="text-base font-normal opacity-70">({groupe.cartes.length})</span>
              </h2>
            )}
            <div className="grid grid-cols-6 gap-4 auto-rows-[280px]">
              {groupe.cartes.map((carte) => (
                <CarteComponent
                  key={carte.id}
                  nom={nomDe(carte, langue)}
                  image={langue === 'fr' ? carte.imageFr : carte.imageEn}
                  description={langue === 'fr' ? carte.descriptionFr : carte.descriptionEn}
                />
              ))}
            </div>
          </section>
        ))}
      </div>
    </div>
  )
}

export default Catalogue
