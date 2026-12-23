# Spec : noms de nations dérivés de l'adresse MAC

## Objectif

Chaque nation (ESP32) reçoit un nom **déterministe** dérivé de son adresse MAC.
Le même matériel donne toujours le même nom. Les noms doivent être **prononçables en français** et **lisibles sur un petit écran** (OLED, logs série).

Implémentation de référence : `simulation/nation_names.py`.

## Entrée

- Adresse MAC de 6 octets (interface WiFi STA, `esp_read_mac(..., ESP_MAC_WIFI_STA)`).

## Algorithme

1. **Hash** : `h = FNV-1a(mac)` sur 32 bits (offset `2166136261`, prime `16777619`).
2. **Mélange** : `h = fmix32(h + salt)` (finaliseur MurmurHash3), puis `seed = h | 1`.
   Le `| 1` évite la graine nulle du xorshift.
3. **PRNG** : xorshift32 (`<<13`, `>>17`, `<<5`), masqué sur 32 bits à chaque étape.
   L'ordre des appels au PRNG fait partie de la spec : toute réimplémentation doit le respecter.
4. **Inventaire phonémique** tiré dans les tables ci-dessous :
   - 5 onsets distincts parmi 20,
   - 3 voyelles distinctes parmi 8,
   - 3 codas distincts parmi 6 (les codas vides comptent comme valeurs).
5. **Structure** : 2 ou 3 syllabes (`2 + rnd % 2`). Chaque syllabe = onset + voyelle + coda, tirés dans l'inventaire. Deux onsets identiques ne se suivent jamais.
6. **Suffixe** : optionnel (`rnd % 2`), tiré parmi 7 suffixes.
7. **Mise en forme** : `capitalize()`.
8. **Contrôle de lisibilité** : si le nom est rejeté, on passe au `salt` suivant (jusqu'à 20 essais).

## Tables

| Table | Valeurs |
|---|---|
| Onsets (20) | b, d, f, g, j, l, m, n, p, r, s, t, v, z, ch, gr, pr, tr, br, fl |
| Voyelles (8) | a, e, i, o, u, ou, eu, ai |
| Codas (6) | (vide), (vide), n, r, l, m |
| Suffixes (7) | ie, ine, or, ance, ois, on, ia |

## Règles de lisibilité

Un nom est rejeté si :
- il dépasse **10 lettres**,
- il contient **trois lettres identiques** de suite,
- il contient une **consonne doublée** (`nn`, `rr`, `ll`…).

## Contraintes

- **ASCII uniquement** dans les noms produits (affichage OLED, polices).
- **Déterminisme** : une même MAC et un même `salt` donnent toujours le même nom.
- **Collisions** : elles sont rares mais possibles. Le firmware doit vérifier l'unicité à l'enregistrement et, en cas de collision, incrémenter le `salt`. Le `salt` retenu doit être stocké (NVS) pour rester stable après redémarrage.
- **Changement de MAC** : un ESP32 dont la MAC change reçoit un nouveau nom.

## Vecteurs de test

Résultats attendus avec `simulation/nation_names.py` :

| MAC | Nom | Salt |
|---|---|---|
| 90:DA:72:74:54:EC | Varsanance | 0 |
| 90:DA:72:74:64:00 | Puzolon | 0 |
| 90:DA:72:74:5D:30 | Prisoumine | 0 |
| 90:DA:72:74:4F:F4 | Jelfelnur | 0 |
| 90:DA:72:74:6C:60 | Maibrerine | 1 |
| 90:DA:72:74:66:20 | Mergel | 1 |

Toute implémentation (C, MicroPython, autre) doit reproduire ces résultats exactement.

## Points ouverts

- `Jelfelnur` : fin en `-nur`, peu français. Piste : exclure la coda `r` après la voyelle `u`.
- Suffixes `ance` et `ine` sur-représentés. Piste : réduire leur poids.
- Longueur maximale à confirmer (10 ou 8 lettres) selon la taille de l'écran.
