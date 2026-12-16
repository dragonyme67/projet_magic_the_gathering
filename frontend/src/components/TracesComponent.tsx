import { useEffect, useState } from "react"
import type { ReactNode } from "react"
import type { Evenement, LigneDeTrace } from "../interfaces/Partie"
import { lireTraces } from "../api"

interface TracesProps {
  id: number
  evenements: Evenement[]   // relu quand le journal change
}

// règles nombreuses et sans intérêt pour suivre la partie : repliées sous un titre quand elles se suivent
const FAMILLES: Record<string, string[]> = {
  'recherche de la carte du dessus': ['chercher_le_dessus', 'garder_le_dessus'],
  'recherche de la dernière position de la zone': ['chercher_la_derniere_position', 'garder_la_derniere_position'],
  'recherche de la carte à regarder': ['regard_candidat', 'regard_compare', 'regard_garder_le_dessus', 'regard_carte_deja_vue'],
  'recherche de la place sur la pile': ['hauteur_de_chaque_element', 'hauteurs_comparees', 'garder_la_plus_haute'],
  'recherche du sommet de la pile': ['chercher_sommet_pile', 'sommet_candidat', 'sommets_compares', 'garder_le_sommet'],
  'recherche de la couleur la plus abondante': ['chercher_couleur_abondante', 'couleur_candidate', 'couleurs_comparees', 'garder_la_plus_abondante'],
  'recalcul des caractéristiques': [
    'entrer_recalculer', 'recalculer_chaque_objet', 'recalcul_fini', 'refaire_le_calcul',
    'oublier_stats', 'oublier_mots_cles', 'oublier_mal_d_invocation',
    'stats_de_base', 'stats_compteurs', 'stats_bonus', 'stats_ajoutees',
    'mot_cle_de_base', 'mot_cle_donne', 'mot_cle_unique', 'arrive_ce_tour', 'celerite',
    'passer_aux_capacites_passives', 'capacites_passives_verifiees',
  ],
  'vérifications avant priorité': [
    'verifier_avant_priorite', 'verifications_finies', 'partie_continue', 'declencheurs_par_joueur', 'plus_de_declencheur',
  ],
}

const familleDe = new Map(Object.entries(FAMILLES).flatMap(([titre, regles]) => regles.map((regle) => [regle, titre] as const)))

interface Groupe {
  titre: string | undefined   // absent : règle seule
  regles: LigneDeTrace[]
}

function regrouper(regles: LigneDeTrace[]): Groupe[] {
  const groupes: Groupe[] = []
  for (const regle of regles) {
    const titre = familleDe.get(regle.regle)
    const dernier = groupes.at(-1)
    if (titre && dernier?.titre === titre) dernier.regles.push(regle)
    else groupes.push({ titre, regles: [regle] })
  }
  return groupes
}

// ce qui a changé entre le début et la fin : un fait ajouté puis retiré n'a servi qu'au calcul
function bilan(lignes: LigneDeTrace[]) {
  const soldes = new Map<string, number>()
  for (const { genre, faits } of lignes) {
    if (genre === 'ajoute') soldes.set(faits, (soldes.get(faits) ?? 0) + 1)
    if (genre === 'retire') soldes.set(faits, (soldes.get(faits) ?? 0) - 1)
  }
  const faits = [...soldes]
  return {
    ajoutes: faits.filter(([, solde]) => solde > 0).map(([fait]) => fait),
    retires: faits.filter(([, solde]) => solde < 0).map(([fait]) => fait),
    temporaires: faits.filter(([, solde]) => solde === 0).map(([fait]) => fait),
  }
}

function Section({ titre, children }: { titre: string; children: ReactNode }) {
  return (
    <section className="mt-2 first:mt-0">
      <h4 className="mb-0.5 rounded bg-[#41705b]/70 px-1 py-0.5 font-sans font-bold text-[#f2efe4]">{titre}</h4>
      {children}
    </section>
  )
}

function Repli({ titre, children }: { titre: string; children: ReactNode }) {
  return (
    <details>
      <summary className="cursor-pointer text-[#9fc3e7]">{titre}</summary>
      <div className="ml-1 border-l border-[#9fc3e7]/40 pl-2">{children}</div>
    </details>
  )
}

function Regle({ ligne }: { ligne: LigneDeTrace }) {
  return (
    <div className="font-bold text-[#e4d194]">
      {ligne.regle} <span className="font-normal text-[#f2efe4] opacity-60">{ligne.faits}</span>
    </div>
  )
}

function TracesComponent({ id, evenements }: TracesProps) {
  const [lignes, setLignes] = useState<LigneDeTrace[] | null>(null)
  const [erreur, setErreur] = useState<string | null>(null)

  useEffect(() => {
    let ignore = false
    lireTraces(id)
      .then((l) => { if (!ignore) { setLignes(l); setErreur(null) } })
      .catch((e: Error) => { if (!ignore) setErreur(e.message) })
    return () => { ignore = true }
  }, [id, evenements])

  if (erreur) return <p className="px-1 text-[#f3c5b8]">{erreur}</p>
  if (!lignes) return <p className="px-1 opacity-60">Lecture des traces…</p>
  if (lignes.length === 0) return <p className="px-1 text-[0.65rem] opacity-60">aucune règle</p>

  const duJoueur = lignes.filter((l) => l.genre === 'joueur')
  const groupes = regrouper(lignes.filter((l) => l.genre === 'regle'))
  const { ajoutes, retires, temporaires } = bilan(lignes)
  const evenement = evenements.find((e) => e.id === id)
  const cause = evenements.find((e) => e.id === evenement?.cause)

  return (
    <div className="my-1 ml-2 rounded border-l-2 border-[#9fc3e7]/60 bg-[#10241c]/50 p-1 font-mono text-[0.65rem] leading-snug break-words">
      {duJoueur.length > 0 && (
        <Section titre="Faits ajoutés par le joueur">
          {duJoueur.map((l, i) => <div key={i} className="text-[#9fd6a3]">+ {l.faits}</div>)}
        </Section>
      )}
      {duJoueur.length === 0 && cause && (
        <Section titre="Provoqué par">
          <div>[{cause.id}] {cause.texte}</div>
        </Section>
      )}
      <Section titre="Règles déclenchées">
        {groupes.map(({ titre, regles }, i) => titre && regles.length > 1
          ? <Repli key={i} titre={`${titre} (${regles.length} règles)`}>{regles.map((l, j) => <Regle key={j} ligne={l} />)}</Repli>
          : <Regle key={i} ligne={regles[0]} />)}
      </Section>
      <Section titre="Faits déduits et supprimés">
        {ajoutes.length + retires.length === 0 && <div className="opacity-60">aucun changement</div>}
        {ajoutes.map((fait) => <div key={fait} className="text-[#9fd6a3]">+ {fait}</div>)}
        {retires.map((fait) => <div key={fait} className="text-[#f3a898]">− {fait}</div>)}
        {temporaires.length > 0 && (
          <Repli titre={`faits temporaires ou inchangés (${temporaires.length})`}>
            {temporaires.map((fait) => <div key={fait} className="opacity-70">{fait}</div>)}
          </Repli>
        )}
      </Section>
    </div>
  )
}

export default TracesComponent
