import type { Carte } from "./Carte"

export interface Capacite {
  indice: number
  genre: 'activee' | 'mana' | 'loyaute' | 'declenchee'
  texte: string  // texte Oracle (anglais), lu par le moteur
  texteAffiche: string  // la même ligne dans le texte imprimé (français)
  supportee: boolean
  raison: string  // pourquoi elle n'est pas gérée ; vide si elle l'est
  manaManquant: number  // mana qu'il manque dans la réserve pour l'activer ; 0 si payable
  energieManquante: number  // énergie qu'il manque pour l'activer ; 0 si le joueur en a assez
}

export interface CarteEnJeu extends Carte {
  id: number
  mana: string
  engage: boolean
  degats: number
  force: string
  endurance: string
  jeton: boolean
  attacheA: number
  controleur: number
  compteurs: Record<string, number>
  manaManquant: number  // mana qu'il manque dans la réserve pour lancer la carte (X = 0) ; 0 si payable
  energieManquante: number  // énergie qu'il manque pour lancer la carte ; 0 si le joueur en a assez
  xMaximum: number  // plus grand X payable ; -1 si la carte n'est pas payable
  capacites: Capacite[]
  ligneType: string
  typeAffiche: string
  estTerrain: boolean
  estCreature: boolean
  malDInvocation: boolean  // arrivée ce tour, sans célérité : ne peut ni attaquer ni utiliser {T} ; peut bloquer
}

export interface JoueurPartie {
  nom: string
  vie: number
  energie: number
  perdu: boolean
  terrainsJoues: number
  reserve: Record<string, number>
  bibliotheque: number
  main: CarteEnJeu[]
  champ_de_bataille: CarteEnJeu[]
  cimetiere: CarteEnJeu[]
  exil: CarteEnJeu[]
}

export interface Cible {
  joueur: boolean
  id: number
  nom?: string
}

export interface ElementPile {
  genre: 'sort' | 'capacite_activee' | 'capacite_declenchee'
  controleur: number
  source: CarteEnJeu
  x: number
  capacite: number
  mode: number  // mode choisi d'un sort modal (rang du « • ») ; -1 sinon
  cibles: Cible[]
}

export interface Attaque {
  attaquant: number
  cible: Cible
  bloqueurs: number[]
  aRepartir: boolean  // l'attaquant doit répartir ses dégâts entre ses bloqueurs maintenant
  pietinement: boolean
}

export interface ChoixEnAttente {
  joueur: number
  genre: 'defausse' | 'surveillance' | 'oui_non' | 'mode' | 'ordre' | 'legende' | 'fond' | 'cible' | 'fabrication'
  min: number
  max: number
  source: number
  options: number[]  // genre 'cible' : objet, ou joueur J codé -1 - J
  cartes: CarteEnJeu[]
}

export interface DeclencheurEnAttente {
  source: CarteEnJeu
  controleur: number
  texte: string
}

export interface Partie {
  graine: number
  tour: number
  phase: string
  etape: string
  joueurActif: number
  joueurAttendu: number
  joueurAvecPriorite: number
  passesConsecutives: number
  modeBac: boolean
  partieTerminee: boolean
  vainqueur: number
  declaration: 'aucune' | 'attaquants' | 'bloqueurs' | 'repartition'
  combat: Attaque[]
  choixEnAttente: ChoixEnAttente | null
  miseEnPlace: { decideur: number; mulligans: number[] } | null
  declencheursEnAttente: DeclencheurEnAttente[]
  preventionCombat: string | null  // carte qui prévient les dégâts de combat aux joueurs ce tour ; null sinon
  pile: ElementPile[]
  joueurs: JoueurPartie[]
}

export interface Evenement {
  id: number
  cause: number
  source: string
  type: string
  regle: string
  cr: string
  texte: string
  parametres: Record<string, number>
}

export interface ReponseAction {
  accepte?: boolean
  refus?: string
  regle?: string
  parametres?: Record<string, number>
  error?: string
  evenements?: Evenement[]
  partieTerminee?: boolean
  vainqueur?: number
  partie?: Partie
}
