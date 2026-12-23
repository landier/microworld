"""Variante 'français prononçable' du générateur MAC -> nom de nation.

Changements par rapport à v1 :
- onsets français courants (pas de qu, x, zh, kr, ql...)
- voyelles françaises (a e i o u ou eu ai)
- codas peu nombreux, syllabes ouvertes majoritaires (CV / CVC)
- 2 ou 3 syllabes seulement, longueur max 10 caractères
- suffixes à consonance française (ie, ine, or, ance, ois, on, ia)
- rejets déterministes (salt) si le nom est trop long ou difficile à lire
"""
import sys

M32 = 0xFFFFFFFF

ONSETS = ["b", "d", "f", "g", "j", "l", "m", "n", "p", "r",
          "s", "t", "v", "z", "ch", "gr", "pr", "tr", "br", "fl"]
NUCLEI = ["a", "e", "i", "o", "u", "ou", "eu", "ai"]
CODAS = ["", "", "n", "r", "l", "m"]          # syllabes surtout ouvertes
SUFFIX = ["ie", "ine", "or", "ance", "ois", "on", "ia"]

N_ON, N_NU, N_CO, N_SU = len(ONSETS), len(NUCLEI), len(CODAS), len(SUFFIX)
MAX_LEN = 10
VOWELS = set("aeiouy")


class Rng:
    def __init__(self, seed):
        self.s = seed & M32

    def rnd(self):
        s = self.s
        s ^= (s << 13) & M32
        s ^= s >> 17
        s ^= (s << 5) & M32
        self.s = s
        return s


def fnv1a(data):
    h = 2166136261
    for b in data:
        h ^= b
        h = (h * 16777619) & M32
    return h


def fmix32(h):
    h &= M32
    h ^= h >> 16
    h = (h * 0x85EBCA6B) & M32
    h ^= h >> 13
    h = (h * 0xC2B2AE35) & M32
    h ^= h >> 16
    return h


def pick(rng, k, n):
    used = [False] * n
    out = []
    for _ in range(k):
        while True:
            x = rng.rnd() % n
            if not used[x]:
                break
        used[x] = True
        out.append(x)
    return out


def generate(mac, salt=0):
    rng = Rng(fmix32(fnv1a(mac) + salt) | 1)
    on = pick(rng, 5, N_ON)
    nu = pick(rng, 3, N_NU)
    co = pick(rng, 3, N_CO)
    nsyl = 2 + rng.rnd() % 2            # 2 ou 3 syllabes
    suf = rng.rnd() % 2
    su = rng.rnd() % N_SU

    parts, prev = [], None
    for _ in range(nsyl):
        o = on[rng.rnd() % 5]
        while o == prev:                # pas deux onsets identiques de suite
            o = on[rng.rnd() % 5]
        prev = o
        parts.append(ONSETS[o] + NUCLEI[nu[rng.rnd() % 3]] + CODAS[co[rng.rnd() % 3]])
    name = "".join(parts)
    if suf:
        name += SUFFIX[su]
    return name.capitalize(), (nsyl, SUFFIX[su] if suf else None)


def readable(name):
    if len(name) > MAX_LEN:
        return False
    low = name.lower()
    for i in range(len(low) - 2):       # pas trois lettres identiques
        if low[i] == low[i + 1] == low[i + 2]:
            return False
    for i in range(len(low) - 1):       # pas de consonne doublée (nn, rr, ll...)
        if low[i] == low[i + 1] and low[i] not in VOWELS:
            return False
    return True


def nation_name(mac):
    for salt in range(20):
        name, info = generate(mac, salt)
        if readable(name):
            return name, salt, info
    return name, -1, info


def parse_mac(text):
    return bytes(int(x, 16) for x in text.strip().split(":"))


if __name__ == "__main__":
    data = [
        ("Chüchü", "90:DA:72:74:54:EC"),
        ("Jétlüf", "90:DA:72:74:64:00"),
        ("Jüjüfouch", "90:DA:72:74:5D:30"),
        ("Sèmè", "90:DA:72:74:4F:F4"),
        ("Tsâtlân", "90:DA:72:74:6C:60"),
        ("Tsytlô", "90:DA:72:74:66:20"),
    ]
    names = []
    for nation, mac_txt in data:
        name, salt, (nsyl, suf) = nation_name(parse_mac(mac_txt))
        names.append(name)
        print(f"{nation:<10} {mac_txt}  ->  {name:<10} "
              f"syll={nsyl} suffixe={suf or '-'} salt={salt}")
    print()
    print("Collisions :", len(names) - len(set(names)))
