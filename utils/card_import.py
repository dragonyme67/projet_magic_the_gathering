import requests
import json
import sys
import os

# Télécharge un set en français et en anglais, puis son set de jetons (« t » + code, ex. tkld).
# Les jetons n'existent souvent qu'en anglais : on prend alors la version anglaise.

if len(sys.argv) != 2:
    print(f"Usage : python3 {sys.argv[0]} <code_set>")
    sys.exit(1)

set_code = sys.argv[1].lower()

headers = {
    "User-Agent": "ProjetMagic/1.0",
    "Accept": "application/json"
}


# Toutes les cartes de la recherche ; liste vide si elle ne trouve rien (404 chez Scryfall)
def rechercher(requete):
    url = "https://api.scryfall.com/cards/search"
    params = {
        "q": requete,
        "unique": "prints",
        "order": "set"
    }
    cards = []

    while url:
        response = requests.get(url, params=params, headers=headers)
        if response.status_code == 404:
            return []
        response.raise_for_status()
        data = response.json()

        cards.extend(data["data"])
        url = data.get("next_page")
        params = None

    return cards


def enregistrer(cards, code):
    filename = f"resources/{code}.json"
    with open(filename, "w", encoding="utf-8") as f:
        json.dump(cards, f, ensure_ascii=False, indent=2)
    return filename


os.makedirs("resources", exist_ok=True)

# français pour le jeu, anglais pour l'affichage du catalogue en anglais
cards_fr = rechercher(f"e:{set_code} lang:fr")
cards_en = rechercher(f"e:{set_code} lang:en")
filename = enregistrer(cards_fr + cards_en, set_code)
print(f"{len(cards_fr)} cartes en français et {len(cards_en)} en anglais téléchargées dans {filename}")

tokens_code = f"t{set_code}"
tokens = rechercher(f"e:{tokens_code} lang:fr")
langue = "français"
if not tokens:
    tokens = rechercher(f"e:{tokens_code}")
    langue = "anglais"

if tokens:
    filename = enregistrer(tokens, tokens_code)
    print(f"{len(tokens)} jetons téléchargés en {langue} dans {filename}")
else:
    print(f"Aucun set de jetons {tokens_code} chez Scryfall")
