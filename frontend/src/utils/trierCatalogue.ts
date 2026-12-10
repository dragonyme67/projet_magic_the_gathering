import type { CarteCatalogue } from '../interfaces/Carte'

export type Langue = 'fr' | 'en'
export type Tri = 'az' | 'za' | 'type' | 'cout' | 'couleur' | 'set' | 'id'

export interface Groupe {
  titre: string  // vide : pas d'en-tête (tri alphabétique)
  cartes: CarteCatalogue[]
}

export const nomDe = (carte: CarteCatalogue, langue: Langue) =>
  (langue === 'fr' ? carte.nomFr : carte.nomEn) || carte.nomEn

const comparerNoms = (langue: Langue) => (a: CarteCatalogue, b: CarteCatalogue) =>
  nomDe(a, langue).localeCompare(nomDe(b, langue), langue, { sensitivity: 'base' })

// lu dans la ligne de type anglaise ; « Artifact Creature » est une créature
const TYPES: { motif: string, titre: string }[] = [
  { motif: 'Creature', titre: 'Créatures' },
  { motif: 'Planeswalker', titre: 'Planeswalkers' },
  { motif: 'Artifact', titre: 'Artefacts' },
  { motif: 'Enchantment', titre: 'Enchantements' },
  { motif: 'Instant', titre: 'Éphémères' },
  { motif: 'Sorcery', titre: 'Rituels' },
  { motif: 'Land', titre: 'Terrains' },
]

function rangDuType(carte: CarteCatalogue) {
  const rang = TYPES.findIndex((type) => carte.typeEn.includes(type.motif))
  return rang < 0 ? TYPES.length : rang
}

const COULEURS: Record<string, string> = { W: 'Blanc', U: 'Bleu', B: 'Noir', R: 'Rouge', G: 'Vert' }
const ORDRE_COULEURS = ['W', 'U', 'B', 'R', 'G']

// blanc, bleu, noir, rouge, vert, multicolore, incolore
function rangDeCouleur(carte: CarteCatalogue) {
  if (carte.couleurs.length === 1) return ORDRE_COULEURS.indexOf(carte.couleurs[0])
  return carte.couleurs.length > 1 ? ORDRE_COULEURS.length : ORDRE_COULEURS.length + 1
}

function titreDeCouleur(carte: CarteCatalogue) {
  if (carte.couleurs.length === 1) return COULEURS[carte.couleurs[0]] ?? carte.couleurs[0]
  return carte.couleurs.length > 1 ? 'Multicolore' : 'Incolore'
}

// « 12a » → 12
const numero = (carte: CarteCatalogue) => parseInt(carte.numero, 10) || 0

// cartes déjà triées : les voisines qui ont le même titre forment un groupe
function grouper(triees: CarteCatalogue[], titre: (c: CarteCatalogue) => string): Groupe[] {
  const groupes: Groupe[] = []
  for (const carte of triees) {
    const t = titre(carte)
    const dernier = groupes[groupes.length - 1]
    if (dernier && dernier.titre === t) dernier.cartes.push(carte)
    else groupes.push({ titre: t, cartes: [carte] })
  }
  return groupes
}

// trie par rang, puis par nom
const parRang = (cartes: CarteCatalogue[], langue: Langue, rang: (c: CarteCatalogue) => number) =>
  [...cartes].sort((a, b) => rang(a) - rang(b) || comparerNoms(langue)(a, b))

export function trierCatalogue(cartes: CarteCatalogue[], tri: Tri, langue: Langue): Groupe[] {
  switch (tri) {
    case 'az':
      return [{ titre: '', cartes: [...cartes].sort(comparerNoms(langue)) }]
    case 'za':
      return [{ titre: '', cartes: [...cartes].sort((a, b) => comparerNoms(langue)(b, a)) }]
    case 'type':
      return grouper(parRang(cartes, langue, rangDuType), (c) => TYPES[rangDuType(c)]?.titre ?? 'Autres')
    case 'cout':
      return grouper(parRang(cartes, langue, (c) => c.cmc), (c) => `Coût ${c.cmc}`)
    case 'couleur':
      return grouper(parRang(cartes, langue, rangDeCouleur), titreDeCouleur)
    case 'id':
      return [{ titre: '', cartes: [...cartes].sort((a, b) => (a.id < b.id ? -1 : a.id > b.id ? 1 : 0)) }]
    case 'set': {
      // dans l'ordre du set (numéro de collection)
      const triees = [...cartes].sort((a, b) => a.nomSet.localeCompare(b.nomSet) || numero(a) - numero(b))
      return grouper(triees, (c) => `${c.nomSet} (${c.codeSet.toUpperCase()})`)
    }
  }
}

// minuscules, sans accents : « Éther » et « ether » se trouvent l'un l'autre
const normaliser = (texte: string) => texte.normalize('NFD').replace(/[̀-ͯ]/g, '').toLowerCase().trim()

// cartes dont le nom français ou anglais contient la recherche
export function filtrerParNom(cartes: CarteCatalogue[], recherche: string): CarteCatalogue[] {
  const cherche = normaliser(recherche)
  if (!cherche) return cartes
  return cartes.filter((carte) => normaliser(carte.nomFr).includes(cherche) || normaliser(carte.nomEn).includes(cherche))
}
