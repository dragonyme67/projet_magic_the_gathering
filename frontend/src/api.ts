import type { Cible, Evenement, Partie, ReponseAction } from "./interfaces/Partie"

// Les routes du jeu : voir openapi.yaml à la racine du projet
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

// la partie en cours si le serveur en a une, sinon une nouvelle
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

// pour chaque « target » du sort (ou de la capacité), les cibles légales
export async function lireCibles(joueur: number, objet: number, mode: number, capacite: number): Promise<Cible[][]> {
  const reponse = await fetch(`/api/jeu/cibles?joueur=${joueur}&objet=${objet}&mode=${mode}&capacite=${capacite}`)
  return lireJson<Cible[][]>(reponse)
}
