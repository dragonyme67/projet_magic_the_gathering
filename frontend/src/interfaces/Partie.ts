import type { Carte } from "./Carte"

export interface CarteEnJeu extends Carte {
  id: number
  engage: boolean
}

export interface JoueurPartie {
  nom: string
  vie: number
  terrainsJoues: number
  bibliotheque: number
  main: CarteEnJeu[]
  champ_de_bataille: CarteEnJeu[]
  cimetiere: CarteEnJeu[]
  exil: CarteEnJeu[]
}

export interface Partie {
  graine: number
  tour: number
  phase: string
  etape: string
  joueurActif: number
  joueurAttendu: number
  joueurAvecPriorite: number
  pile: { genre: string; controleur: number; source: CarteEnJeu }[]
  modeBac: boolean
  joueurs: JoueurPartie[]
}

export interface ReponseAction {
  accepte?: boolean
  refus?: string
  regle?: string
  error?: string
  partie?: Partie
}
