import type { Cible, Evenement, LigneDeTrace, Partie, ReponseAction } from "./interfaces/Partie"
import type { DeckResume } from "./interfaces/Deck"

async function lireJson<T>(reponse: Response): Promise<T> {
  const texte = await reponse.text()
  try {
    return JSON.parse(texte) as T
  } catch {
    throw new Error(`Réponse inattendue du serveur (HTTP ${reponse.status})`)
  }
}

export async function envoyer(route: string, corps: object): Promise<ReponseAction> {
  const reponse = await fetch(`/api/jeu/${route}`, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(corps),
  })
  return lireJson<ReponseAction>(reponse)
}

export async function creerPartie(parametres: string): Promise<Partie> {
  const reponse = await fetch(`/api/jeu${parametres}`, { method: 'POST' })
  const json = await lireJson<Partie & { error?: string }>(reponse)
  if (!reponse.ok) throw new Error(json.error ?? `Erreur HTTP : ${reponse.status}`)
  return json
}

export async function partieEnCours(): Promise<Partie> {
  const reponse = await fetch('/api/jeu')
  if (reponse.ok) return lireJson<Partie>(reponse)
  return creerPartie('')
}

export async function lireJournal(): Promise<Evenement[]> {
  const reponse = await fetch('/api/jeu/journal')
  return lireJson<Evenement[]>(reponse)
}

export async function lireExplication(id: number): Promise<Evenement[]> {
  const reponse = await fetch(`/api/jeu/explication?id=${id}`)
  return lireJson<Evenement[]>(reponse)
}

// ce qui mène à l'événement et ce qui en découle ; id = nombre d'événements : actions sans événement
export async function lireTraces(id: number): Promise<LigneDeTrace[]> {
  const reponse = await fetch(`/api/jeu/traces?id=${id}`)
  const json = await lireJson<LigneDeTrace[] & { error?: string }>(reponse)
  if (!reponse.ok) throw new Error(json.error ?? `Erreur HTTP : ${reponse.status}`)
  return json
}

export async function lireCibles(joueur: number, objet: number, mode: number, capacite: number): Promise<Cible[][]> {
  const reponse = await fetch(`/api/jeu/cibles?joueur=${joueur}&objet=${objet}&mode=${mode}&capacite=${capacite}`)
  return lireJson<Cible[][]>(reponse)
}

export async function listerDecks(): Promise<DeckResume[]> {
  const reponse = await fetch('/api/decks')
  const json = await lireJson<DeckResume[] & { error?: string }>(reponse)
  if (!reponse.ok) throw new Error(json.error ?? `Erreur HTTP : ${reponse.status}`)
  return json
}

// contenu : liste « 4 Nom de carte » (Arena, Moxfield…) ou fichier JSON du projet
export async function importerDeck(nom: string, contenu: string): Promise<DeckResume> {
  const reponse = await fetch('/api/decks', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ nom, contenu }),
  })
  const json = await lireJson<DeckResume & { error?: string }>(reponse)
  if (!reponse.ok) throw new Error(json.error ?? `Erreur HTTP : ${reponse.status}`)
  return json
}
