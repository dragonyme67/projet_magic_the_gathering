import { useEffect, useState } from 'react'
import type { Carte } from "../interfaces/Carte"
import CarteComponent from '../components/CarteComponent';

function Catalogue() {

    const [cartes, setCartes] = useState<Carte[]>([]) 
    const [erreur, setErreur] = useState<string | null>(null)
    const [chargement, setChargement] = useState(true)

    useEffect(() => {
    fetch('/api/cartes/catalogue')
      .then((response) => {
        if (!response.ok) {
          throw new Error(`Erreur HTTP : ${response.status}`)
        }
        return response.json()
      })
      .then((data: Carte[]) => {
        setCartes(data)
      })
      .catch((error: Error) => {
        setErreur(error.message)
      })
      .finally(() => {
        setChargement(false)
      })
    }, [])

    return (
    <div className="flex flex-col h-full">
      <h1 className="text-4xl font-bold text-center my-4">Magic the Gathering - Catalogue</h1>

      {chargement && <p>Chargement des cartes...</p>}
      {erreur && <p>Erreur : {erreur}</p>}

      {!chargement && !erreur && cartes.length === 0 && (
          <p>Aucune carte.</p>
      )}

      <div className="h-full min-h-0 overflow-y-auto">
        <div className="grid grid-cols-6 gap-4 auto-rows-[280px]">
          {cartes.map((carte) => (
            <CarteComponent
              key={carte.nom}
              nom={carte.nom}
              image={carte.image}
              description={carte.description}
            />
          ))}
        </div>
      </div>
    </div>
  )
}

export default Catalogue