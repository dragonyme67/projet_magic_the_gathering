const TOUTES_COULEURS = ['W', 'U', 'B', 'R', 'G']

export function couleursDuTexte(texte: string): string[] {
  if (texte.includes('any color')) return TOUTES_COULEURS
  const trouvees: string[] = []
  for (const symbole of texte.matchAll(/\{([WUBRGC])\}/g)) {
    if (!trouvees.includes(symbole[1])) trouvees.push(symbole[1])
  }
  return trouvees
}
