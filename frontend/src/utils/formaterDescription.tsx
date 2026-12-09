function formaterDescription(texte: string) {
  if (!texte) return null

  // Capture tout ce qui se trouve entre accolades { ... }
  const parties = texte.split(/(\{[\w\d/]+\})/)

  return (
    <span>
      {parties.map((partie, index) => {
        if (partie.startsWith('{') && partie.endsWith('}')) {
          // Extraire la valeur brute entre accolades
          const brut = partie.slice(1, -1).toUpperCase()

          // Dictionnaire de traduction pour les symboles spéciaux Mana Font
          let codeSymbole = brut.toLowerCase().replace('/', '')

          if (brut === 'T') {
            codeSymbole = 'tap'
          } else if (brut === 'Q') {
            codeSymbole = 'untap'
          } else if (brut === 'E') {
            codeSymbole = 'e' // Symbole d'énergie
          } else if (brut === 'S') {
            codeSymbole = 's' // Mana neigeux
          }

          return (
            <i
              key={index}
              className={`ms ms-${codeSymbole} ms-cost inline-block mx-0.5`}
            />
          )
        }
        return partie
      })}
    </span>
  )
}

// « (il manque 2 mana et 1 {E}) » avec les symboles ; null si rien ne manque
export function formaterManque(mana: number, energie: number) {
  const manques = [
    ...(mana > 0 ? [`${mana} mana`] : []),
    ...(energie > 0 ? [`${energie} {E}`] : []),
  ]
  if (manques.length === 0) return null
  return <> ({formaterDescription(`il manque ${manques.join(' et ')}`)})</>
}

export default formaterDescription