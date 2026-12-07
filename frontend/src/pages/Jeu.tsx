import { useEffect, useState } from 'react'
import type { CarteEnJeu, Cible, Evenement, Partie, ReponseAction } from "../interfaces/Partie"
import { creerPartie, envoyer, lireCibles, lireJournal } from '../api'
import JoueurComponent from '../components/JoueurComponent'
import type { ZoneClic } from '../components/JoueurComponent'
import InfoPartieComponent from '../components/InfoPartieComponent'
import GuideComponent from '../components/GuideComponent'
import MenuCarteComponent from '../components/MenuCarteComponent'
import CiblesComponent from '../components/CiblesComponent'
import ChoixComponent from '../components/ChoixComponent'
import RefusComponent from '../components/RefusComponent'
import type { Refus } from '../components/RefusComponent'
import PileComponent from '../components/PileComponent'
import JournalComponent from '../components/JournalComponent'
import ModalComponent from '../components/ModalComponent'

interface MenuOuvert {
  carte: CarteEnJeu
  zone: ZoneClic
  proprietaire: number
}

interface DemandeDeCibles {
  titre: string
  exigences: Cible[][]
  suite: (cibles: Cible[]) => void
}

interface Blocage {
  bloqueur: number
  attaquant: number
}

const bouton = 'rounded-full border border-[#d8c27c]/60 bg-[#41705b] px-3 py-1 text-sm font-bold text-[#f2efe4] hover:bg-[#53876f] disabled:opacity-40'

interface Suite {
  route: string
  corps: object
}

// Prochaine action automatique, ou null si le joueur doit décider.
// terminer : tour que le joueur a demandé de terminer (plus d'attaque, on va jusqu'à la fin du tour).
function automatique(partie: Partie, pause: boolean, terminer: number | null): Suite | null {
  if (partie.partieTerminee || partie.choixEnAttente || partie.etape === 'mise_en_place') return null
  const veutTerminer = terminer === partie.tour
  if (partie.declaration === 'attaquants') return veutTerminer ? { route: 'attaquer', corps: { joueur: partie.joueurAttendu, liens: [] } } : null
  if (partie.declaration === 'bloqueurs') return null
  if (partie.pile.length > 0) return pause ? null : { route: 'resoudre', corps: {} }

  switch (partie.etape) {
    case 'entretien':
    case 'pioche':
    case 'fin':
      return { route: 'avancer', corps: { jusqua: 'principale1' } }
    case 'debut_combat':
    case 'attaquants':
    case 'bloqueurs':
    case 'degats_initiative':
    case 'degats':
    case 'fin_combat':
      return { route: 'avancer', corps: { jusqua: veutTerminer ? 'fin' : 'principale2' } }
    case 'principale1':
    case 'principale2':
      return veutTerminer ? { route: 'avancer', corps: { jusqua: 'fin' } } : null
    default:
      return null
  }
}

function Jeu() {
  const [partie, setPartie] = useState<Partie | null>(null)
  const [journal, setJournal] = useState<Evenement[]>([])
  const [erreur, setErreur] = useState<string | null>(null)
  const [refus, setRefus] = useState<Refus | null>(null)
  const [menu, setMenu] = useState<MenuOuvert | null>(null)
  const [demande, setDemande] = useState<DemandeDeCibles | null>(null)
  const [equipage, setEquipage] = useState<{ vehicule: CarteEnJeu; force: number; choisis: number[] } | null>(null)
  const [voirAdverse, setVoirAdverse] = useState(false)
  const [pause, setPause] = useState(false)
  const [terminer, setTerminer] = useState<number | null>(null)  // tour que le joueur a demandé de terminer
  const [attaquants, setAttaquants] = useState<number[]>([])
  const [cibleAttaque, setCibleAttaque] = useState('joueur')
  const [bloqueur, setBloqueur] = useState<number | null>(null)
  const [blocages, setBlocages] = useState<Blocage[]>([])

  function reinitialiser() {
    setMenu(null)
    setDemande(null)
    setEquipage(null)
    setAttaquants([])
    setBloqueur(null)
    setBlocages([])
    setCibleAttaque('joueur')
    setTerminer(null)
  }

  async function nouvelle(parametres: string) {
    try {
      reinitialiser()
      setPartie(await creerPartie(parametres))
      setJournal(await lireJournal())
      setErreur(null)
    } catch (e) {
      setErreur((e as Error).message)
    }
  }

  useEffect(() => {
    let ignore = false
    creerPartie('')
      .then(async (p) => {
        if (ignore) return
        setPartie(p)
        setJournal(await lireJournal())
      })
      .catch((e: Error) => { if (!ignore) setErreur(e.message) })
    return () => { ignore = true }
  }, [])

  // true si l'action a été acceptée ; sinon la raison s'affiche
  async function agir(route: string, corps: object): Promise<boolean> {
    if (!partie) return false
    try {
      const reponse: ReponseAction = await envoyer(route, { joueur: partie.joueurAttendu, ...corps })
      if (reponse.partie) setPartie(reponse.partie)
      setJournal(await lireJournal())
      if (reponse.accepte === true) return true
      setRefus({ texte: reponse.refus ?? reponse.error ?? 'Action impossible.', regle: reponse.regle ?? '', cr: reponse.evenements?.[0]?.cr ?? '' })
    } catch (e) {
      setErreur((e as Error).message)
    }
    return false
  }

  // les étapes où personne n'a de décision à prendre se passent toutes seules
  useEffect(() => {
    if (!partie) return
    const suite = automatique(partie, pause, terminer)
    if (!suite) return
    const minuteur = setTimeout(() => { void agir(suite.route, suite.corps) }, 350)
    return () => clearTimeout(minuteur)
    // oxlint-disable-next-line react-hooks/exhaustive-deps
  }, [partie, pause, terminer])

  if (erreur && !partie) {
    return <main className="flex flex-1 items-center justify-center bg-[#41705b] text-[#f3c5b8]">Erreur : {erreur}</main>
  }
  if (!partie) {
    return <main className="flex flex-1 items-center justify-center bg-[#41705b] font-titre text-lg text-[#f2efe4]">Création de la partie...</main>
  }

  const attendu = partie.joueurAttendu
  const autre = 1 - attendu
  const declaration = partie.declaration

  async function lancer(carte: CarteEnJeu, x: number, mode: number) {
    const exigences = await lireCibles(attendu, carte.id, mode, -1)
    const envoi = (cibles: Cible[]) => agir('lancer', { objet: carte.id, x, mode, cibles })
    setMenu(null)
    if (exigences.length === 0) {
      await envoi([])
      return
    }
    setDemande({ titre: `Cibles de ${carte.nom}`, exigences, suite: (cibles) => { setDemande(null); void envoi(cibles) } })
  }

  async function activer(carte: CarteEnJeu, indice: number) {
    const exigences = await lireCibles(attendu, carte.id, 0, indice)
    const envoi = (cibles: Cible[]) => agir('activer-capacite', { objet: carte.id, capacite: indice, cibles })
    setMenu(null)
    if (exigences.length === 0) {
      await envoi([])
      return
    }
    setDemande({ titre: `Cibles de ${carte.nom}`, exigences, suite: (cibles) => { setDemande(null); void envoi(cibles) } })
  }

  function surClicCarte(carte: CarteEnJeu, zone: ZoneClic, proprietaire: number) {
    if (declaration === 'attaquants' && zone === 'champ' && proprietaire === attendu) {
      setAttaquants(attaquants.includes(carte.id) ? attaquants.filter((id) => id !== carte.id) : [...attaquants, carte.id])
      return
    }
    if (declaration === 'bloqueurs') {
      if (zone === 'champ' && proprietaire === attendu) {
        setBloqueur(carte.id)
        return
      }
      if (zone === 'champ' && bloqueur !== null && partie!.combat.some((a) => a.attaquant === carte.id)) {
        setBlocages([...blocages.filter((b) => b.bloqueur !== bloqueur), { bloqueur, attaquant: carte.id }])
        setBloqueur(null)
        return
      }
    }
    setMenu({ carte, zone, proprietaire })
  }

  async function validerAttaquants() {
    const [genre, id] = cibleAttaque.split(':')
    const vers = genre === 'joueur' ? autre : Number(id)
    const liens = attaquants.map((de) => ({ de, joueur: genre === 'joueur', vers }))
    if (await agir('attaquer', { liens })) reinitialiser()
  }

  async function validerBlocages() {
    const liens = blocages.map((b) => ({ de: b.bloqueur, joueur: false, vers: b.attaquant }))
    if (await agir('bloquer', { liens })) reinitialiser()
  }

  const etiquettes: Record<number, string> = {}
  for (const attaque of partie.combat) {
    etiquettes[attaque.attaquant] = 'attaque'
    for (const b of attaque.bloqueurs) etiquettes[b] = 'bloque'
  }
  for (const b of blocages) etiquettes[b.bloqueur] = 'bloquera'

  const selection = [...attaquants, ...(bloqueur !== null ? [bloqueur] : []), ...blocages.map((b) => b.bloqueur)]
  const planeswalkersAdverses = partie.joueurs[autre].champ_de_bataille.filter((c) => c.ligneType.includes('Planeswalker'))

  return (
    <main className="flex min-h-0 flex-1 bg-[radial-gradient(ellipse_at_center,#6b9b7c,#41705b)] text-[#f2efe4]">
      <div className="flex w-56 shrink-0 flex-col border-r border-[#cfe0d0]/25 bg-[#2a4d3f]/55">
        <InfoPartieComponent
          partie={partie}
          voirAdverse={voirAdverse}
          onVoirAdverse={setVoirAdverse}
          pauseSurLaPile={pause}
          onPauseSurLaPile={setPause}
          onPasser={() => void agir('passer-priorite', {})}
          onAbandonner={() => void agir('abandonner', {})}
          onNouvelle={(parametres) => void nouvelle(parametres)}
        />
      </div>

      <div className="flex min-h-0 min-w-0 flex-1 flex-col gap-1 p-2">
        <GuideComponent
          partie={partie}
          journal={journal}
          pause={pause}
          onAllerAuCombat={() => void agir('avancer', { jusqua: 'principale2' })}
          onTerminerLeTour={() => setTerminer(partie.tour)}
          onResoudre={() => void agir('resoudre', {})}
        />
        {declaration === 'attaquants' && (
          <div className="flex shrink-0 flex-wrap items-center gap-3 rounded-lg border border-[#d8c27c] bg-[#2a4d3f] px-3 py-1 text-sm">
            <span className="font-bold">{partie.joueurs[attendu].nom} déclare ses attaquants : cliquez ses créatures ({attaquants.length} choisie(s)).</span>
            <select className="rounded border border-[#cfe0d0]/40 bg-[#10241c] px-1" value={cibleAttaque} onChange={(e) => setCibleAttaque(e.target.value)}>
              <option value="joueur">Attaquer {partie.joueurs[autre].nom}</option>
              {planeswalkersAdverses.map((p) => <option key={p.id} value={`objet:${p.id}`}>Attaquer {p.nom}</option>)}
            </select>
            <button className={bouton} onClick={() => void validerAttaquants()}>{attaquants.length === 0 ? "N'attaquer avec personne" : 'Valider les attaquants'}</button>
          </div>
        )}
        {declaration === 'bloqueurs' && (
          <div className="flex shrink-0 flex-wrap items-center gap-3 rounded-lg border border-[#d8c27c] bg-[#2a4d3f] px-3 py-1 text-sm">
            <span className="font-bold">{partie.joueurs[attendu].nom} déclare ses bloqueurs : cliquez un de ses bloqueurs, puis l'attaquant à bloquer ({blocages.length} blocage(s)).</span>
            <button className={bouton} onClick={() => void validerBlocages()}>{blocages.length === 0 ? 'Ne pas bloquer' : 'Valider les blocages'}</button>
          </div>
        )}

        {partie.joueurs.map((joueur, i) => (
          <JoueurComponent
            key={joueur.nom}
            joueur={joueur}
            indice={i}
            enHaut={i === 0}
            actif={partie.joueurActif === i}
            attendu={attendu === i}
            mainVisible={attendu === i || voirAdverse}
            selection={selection}
            etiquettes={etiquettes}
            onCarte={surClicCarte}
          />
        ))}
      </div>

      <div className="flex w-72 shrink-0 flex-col gap-2 border-l border-[#cfe0d0]/25 bg-[#2a4d3f]/55 p-2">
        <PileComponent partie={partie} />
        <JournalComponent evenements={journal} />
      </div>

      {menu && (
        <MenuCarteComponent
          carte={menu.carte}
          zone={menu.zone}
          aLaMain={menu.proprietaire === attendu}
          onFermer={() => setMenu(null)}
          onJouerTerrain={() => { setMenu(null); void agir('jouer-terrain', { objet: menu.carte.id }) }}
          onLancer={(x, mode) => void lancer(menu.carte, x, mode)}
          onMana={(rang, couleur) => { setMenu(null); void agir('mana', { objet: menu.carte.id, mana: couleur, capacite: rang }) }}
          onActiver={(indice) => void activer(menu.carte, indice)}
          onPiloter={(force) => { setEquipage({ vehicule: menu.carte, force, choisis: [] }); setMenu(null) }}
        />
      )}
      {demande && <CiblesComponent titre={demande.titre} exigences={demande.exigences} onConfirmer={demande.suite} onFermer={() => setDemande(null)} />}
      {equipage && (
        <ModalComponent titre={`Piloter ${equipage.vehicule.nom} (équipage ${equipage.force})`} onFermer={() => setEquipage(null)}>
          <div className="mb-3 flex flex-wrap gap-2">
            {partie.joueurs[attendu].champ_de_bataille.filter((c) => c.estCreature && !c.engage).map((c) => (
              <button
                key={c.id}
                className={`rounded-lg border px-3 py-1 ${equipage.choisis.includes(c.id) ? 'border-[#e4d194] bg-[#d8c27c] text-[#10241c]' : 'border-[#cfe0d0]/40 bg-[#41705b]'}`}
                onClick={() => setEquipage({ ...equipage, choisis: equipage.choisis.includes(c.id) ? equipage.choisis.filter((i) => i !== c.id) : [...equipage.choisis, c.id] })}
              >
                {c.nom} (force {c.force})
              </button>
            ))}
          </div>
          <button className={bouton} onClick={() => { const e = equipage; setEquipage(null); void agir('piloter', { objet: e.vehicule.id, equipage: e.choisis }) }}>Piloter</button>
        </ModalComponent>
      )}
      {partie.choixEnAttente && (
        <ChoixComponent
          key={`${partie.choixEnAttente.genre}-${partie.choixEnAttente.options.join(',')}`}
          partie={partie}
          choix={partie.choixEnAttente}
          onChoisir={(ids) => void agir('choisir', { choix: ids })}
        />
      )}
      {refus && <RefusComponent refus={refus} onFermer={() => setRefus(null)} />}
    </main>
  )
}

export default Jeu
