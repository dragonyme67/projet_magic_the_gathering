export interface Carte {
  nom: string
  image: string
  description : string
}

// une carte du catalogue, dans les deux langues
export interface CarteCatalogue {
  id: string
  nomFr: string
  nomEn: string
  imageFr: string
  imageEn: string
  descriptionFr: string
  descriptionEn: string
  typeFr: string
  typeEn: string
  mana: string
  cmc: number
  couleurs: string[]
  codeSet: string
  nomSet: string
  numero: string
}
