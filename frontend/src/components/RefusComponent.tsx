import ModalComponent from "./ModalComponent"

export interface Refus {
  texte: string
  regle: string
  cr: string
}

function RefusComponent({ refus, onFermer }: { refus: Refus; onFermer: () => void }) {
  return (
    <ModalComponent titre="Action refusée" onFermer={onFermer}>
      <p className="text-lg">{refus.texte}</p>
      <p className="mt-2 text-sm opacity-70">Règle : {refus.regle}{refus.cr && ` · règle officielle ${refus.cr}`}</p>
    </ModalComponent>
  )
}

export default RefusComponent
