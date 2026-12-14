import { useEffect, useState } from 'react'
import type { CarteEnJeu, Cible, Evenement, Partie, ReponseAction } from "../interfaces/Partie"
import { creerPartie, envoyer, lireCibles, lireJournal, partieEnCours } from '../api'
import JoueurComponent from '../components/JoueurComponent'
import type { ZoneClic } from '../components/JoueurComponent'
import InfoPartieComponent from '../components/InfoPartieComponent'
import ActionComponent from '../components/ActionComponent'
import MenuCarteComponent from '../components/MenuCarteComponent'
import CiblesComponent from '../components/CiblesComponent'
import ChoixComponent from '../components/ChoixComponent'
import RefusComponent from '../components/RefusComponent'
import RepartitionComponent from '../components/RepartitionComponent'
import type { Refus } from '../components/RefusComponent'
import PileComponent from '../components/PileComponent'
import JournalComponent from '../components/JournalComponent'
import ModalComponent from '../components/ModalComponent'
import { couleursDuTexte } from '../utils/couleursMana'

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

// Prochaine action automatique, ou null si le joueur doit décider
function automatique(partie: Partie, pause: boolean): Suite | null {
  if (partie.partieTerminee || partie.choixEnAttente || partie.etape === 'mise_en_place') return null
  if (partie.declaration !== 'aucune') return null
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
      return { route: 'avancer', corps: { jusqua: 'principale2' } }
    default:
      return null
  }
}

function carteActuelle(partie: Partie, carte: CarteEnJeu): CarteEnJeu {
  for (const joueur of partie.joueurs) {
    for (const zone of [joueur.main, joueur.champ_de_bataille, joueur.cimetiere, joueur.exil]) {
      const trouvee = zone.find((c) => c.id === carte.id)
      if (trouvee) return trouvee
    }
  }
  return carte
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
  // action en attente de confirmation : du mana non dépensé serait perdu
  const [avertissement, setAvertissement] = useState<{ mana: number; suite: () => void } | null>(null)
  const [pause, setPause] = useState(false)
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
    partieEnCours()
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
    const suite = automatique(partie, pause)
    if (!suite) return
    const minuteur = setTimeout(() => { void agir(suite.route, suite.corps) }, 350)
    return () => clearTimeout(minuteur)
    // oxlint-disable-next-line react-hooks/exhaustive-deps
  }, [partie, pause])

  if (erreur && !partie) {
    return <div className="flex flex-1 items-center justify-center bg-[#41705b] text-[#f3c5b8]">Erreur : {erreur}</div>
  }
  if (!partie) {
    return <div className="flex flex-1 items-center justify-center bg-[#41705b] font-titre text-lg text-[#f2efe4]">Création de la partie...</div>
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

  function gererClicTerrainEnJeu(carte: CarteEnJeu, proprietaire: number): boolean {
    if (proprietaire !== attendu) return true
    if (carte.engage) {
      void agir('degager', { objet: carte.id })
      return true
    }
    const capacitesMana = carte.capacites.filter((c) => c.genre === 'mana')
    const capacitesAutres = carte.capacites.filter((c) => c.genre === 'activee' || c.genre === 'loyaute')
    // sans l'énergie nécessaire, le menu s'ouvre et montre le bouton grisé
    if (capacitesMana.length === 1 && capacitesAutres.length === 0 && capacitesMana[0].energieManquante === 0) {
      const couleurs = couleursDuTexte(capacitesMana[0].texte)
      if (couleurs.length <= 1) {
        void agir('mana', { objet: carte.id, mana: couleurs[0] ?? null, capacite: 0 })
        return true
      }
    }
    return false
  }

  function surClicCarte(carte: CarteEnJeu, zone: ZoneClic, proprietaire: number) {
    if (declaration === 'attaquants' && zone === 'champ' && proprietaire === attendu && (!carte.estTerrain || carte.estCreature)) {
      setAttaquants(attaquants.includes(carte.id) ? attaquants.filter((id) => id !== carte.id) : [...attaquants, carte.id])
      return
    }
    if (declaration === 'bloqueurs') {
      if (zone === 'champ' && proprietaire === attendu && (!carte.estTerrain || carte.estCreature)) {
        setBloqueur(carte.id)
        return
      }
      if (zone === 'champ' && bloqueur !== null && partie!.combat.some((a) => a.attaquant === carte.id)) {
        setBlocages([...blocages.filter((b) => b.bloqueur !== bloqueur), { bloqueur, attaquant: carte.id }])
        setBloqueur(null)
        return
      }
    }
    if (zone === 'champ' && carte.estTerrain && gererClicTerrainEnJeu(carte, proprietaire)) {
      return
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

  // le menu affiche la carte telle qu'elle est maintenant (réserve de mana, engagée…), pas telle qu'elle était à l'ouverture
  const carteDuMenu = menu ? carteActuelle(partie, menu.carte) : null

  // la réserve se vide à chaque changement d'étape (règle 500.4) : prévenir avant
  function sansPerdreDeMana(suite: () => void) {
    const mana = Object.values(partie!.joueurs[attendu].reserve).reduce((total, n) => total + n, 0)
    if (mana > 0) setAvertissement({ mana, suite })
    else suite()
  }

  const selection = [...attaquants, ...(bloqueur !== null ? [bloqueur] : []), ...blocages.map((b) => b.bloqueur)]
  const champs = partie.joueurs.flatMap((j) => j.champ_de_bataille)
  const attaches = champs.filter((c) => c.attacheA >= 0 && champs.some((h) => h.id === c.attacheA && !h.estTerrain))
  const repartition = declaration === 'repartition' && !partie.choixEnAttente ? partie.combat.find((a) => a.aRepartir) : undefined
  const planeswalkersAdverses = partie.joueurs[autre].champ_de_bataille.filter((c) => c.ligneType.includes('Planeswalker'))

  return (
    <div className="flex h-full flex-1 bg-[radial-gradient(ellipse_at_center,#6b9b7c,#41705b)] text-[#f2efe4]">
      <div className="flex w-56 shrink-0 flex-col border-r border-[#cfe0d0]/25 bg-[#2a4d3f]/55">
        <InfoPartieComponent
          partie={partie}
          voirAdverse={voirAdverse}
          onVoirAdverse={setVoirAdverse}
          pauseSurLaPile={pause}
          onPauseSurLaPile={setPause}
          onPasser={() => sansPerdreDeMana(() => void agir('passer-priorite', {}))}
          onAbandonner={() => void agir('abandonner', {})}
          onNouvelle={(parametres) => void nouvelle(parametres)}
        />
      </div>

      <div className="flex min-h-0 min-w-0 flex-1 flex-col gap-1 p-2">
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
            attaches={attaches}
            onCarte={surClicCarte}
          />
        ))}
      </div>

      <div className="flex w-72 shrink-0 flex-col gap-2 border-l border-[#cfe0d0]/25 bg-[#2a4d3f]/55 p-2">
        <PileComponent partie={partie} />
        <JournalComponent evenements={journal} />
        <ActionComponent
          partie={partie}
          journal={journal}
          pause={pause}
          nbAttaquants={attaquants.length}
          nbBlocages={blocages.length}
          cibleAttaque={cibleAttaque}
          onCibleAttaque={setCibleAttaque}
          adversaires={planeswalkersAdverses.map((p) => ({ joueur: false, id: p.id, nom: p.nom }))}
          onPhaseSuivante={() => sansPerdreDeMana(() => void agir('avancer', { jusqua: partie.etape === 'principale1' ? 'principale2' : 'fin' }))}
          onResoudre={() => void agir('resoudre', {})}
          onValiderAttaquants={() => void validerAttaquants()}
          onValiderBlocages={() => void validerBlocages()}
        />
      </div>

      {menu && carteDuMenu && (
        <MenuCarteComponent
          carte={carteDuMenu}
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
      {avertissement && (
        <ModalComponent titre="Mana non dépensé" onFermer={() => setAvertissement(null)}>
          <p className="mb-3">
            Il reste {avertissement.mana} mana dans votre réserve. Elle se vide au changement d'étape : ce mana sera perdu.
          </p>
          <div className="flex gap-2">
            <button className={bouton} onClick={() => { const suite = avertissement.suite; setAvertissement(null); suite() }}>Continuer quand même</button>
            <button className={bouton} onClick={() => setAvertissement(null)}>Rester dans cette étape</button>
          </div>
        </ModalComponent>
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
      {repartition && (
        <RepartitionComponent
          key={repartition.attaquant}
          partie={partie}
          attaque={repartition}
          onValider={(quantites) => void agir('repartir-degats', { objet: repartition.attaquant, quantites })}
        />
      )}
      {refus && <RefusComponent refus={refus} onFermer={() => setRefus(null)} />}
    </div>
  )
}

export default Jeu
