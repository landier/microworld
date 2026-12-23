/*
 * Implémentation de docs/spec-noms-nations.md.
 * Doit rester strictement équivalente à simulation/nation_names.py :
 * même hash, même PRNG, même ordre d'appels au PRNG.
 */
#include <string.h>

#include "nation_name.h"

#define MAX_LEN     10u
#define SALT_TRIES  20u
#define BUF         32u   /* pire cas : 3 x 5 + suffixe 4 = 19 caractères */

static const char *const ONSETS[] = {
    "b", "d", "f", "g", "j", "l", "m", "n", "p", "r",
    "s", "t", "v", "z", "ch", "gr", "pr", "tr", "br", "fl"
};
static const char *const NUCLEI[] = {"a", "e", "i", "o", "u", "ou", "eu", "ai"};
static const char *const CODAS[]  = {"", "", "n", "r", "l", "m"};
static const char *const SUFFIX[] = {"ie", "ine", "or", "ance", "ois", "on", "ia"};

#define N_ON ((unsigned)(sizeof ONSETS / sizeof ONSETS[0]))
#define N_NU ((unsigned)(sizeof NUCLEI / sizeof NUCLEI[0]))
#define N_CO ((unsigned)(sizeof CODAS / sizeof CODAS[0]))
#define N_SU ((unsigned)(sizeof SUFFIX / sizeof SUFFIX[0]))

typedef struct { uint32_t s; } rng_t;

/* xorshift32 */
static uint32_t rng_next(rng_t *r)
{
    uint32_t s = r->s;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    r->s = s;
    return s;
}

static uint32_t fnv1a(const uint8_t *d, size_t n)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++) {
        h ^= d[i];
        h *= 16777619u;
    }
    return h;
}

/* finaliseur MurmurHash3 */
static uint32_t fmix32(uint32_t h)
{
    h ^= h >> 16;
    h *= 0x85ebca6bu;
    h ^= h >> 13;
    h *= 0xc2b2ae35u;
    h ^= h >> 16;
    return h;
}

/* k indices distincts tirés parmi n */
static void pick(rng_t *r, uint8_t *out, unsigned k, unsigned n)
{
    uint8_t used[32] = {0};
    for (unsigned i = 0; i < k; i++) {
        unsigned x;
        do {
            x = rng_next(r) % n;
        } while (used[x]);
        used[x] = 1;
        out[i] = (uint8_t)x;
    }
}

static void append(char *b, size_t *len, const char *s)
{
    size_t n = strlen(s);
    memcpy(b + *len, s, n);
    *len += n;
    b[*len] = '\0';
}

static void generate(const uint8_t mac[6], unsigned salt, char b[BUF])
{
    rng_t r = { fmix32(fnv1a(mac, 6) + salt) | 1u };

    uint8_t on[5], nu[3], co[3];
    pick(&r, on, 5, N_ON);
    pick(&r, nu, 3, N_NU);
    pick(&r, co, 3, N_CO);
    unsigned nsyl = 2 + rng_next(&r) % 2;
    unsigned suf  = rng_next(&r) % 2;
    unsigned su   = rng_next(&r) % N_SU;

    size_t len = 0;
    b[0] = '\0';
    int prev = -1;
    for (unsigned s = 0; s < nsyl; s++) {
        unsigned o = on[rng_next(&r) % 5];
        while ((int)o == prev) {          /* pas deux onsets identiques de suite */
            o = on[rng_next(&r) % 5];
        }
        prev = (int)o;
        append(b, &len, ONSETS[o]);
        append(b, &len, NUCLEI[nu[rng_next(&r) % 3]]);
        append(b, &len, CODAS[co[rng_next(&r) % 3]]);
    }
    if (suf) {
        append(b, &len, SUFFIX[su]);
    }
    if (b[0] >= 'a' && b[0] <= 'z') {
        b[0] = (char)(b[0] - 32);         /* majuscule initiale */
    }
}

static char lw(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
}

static int is_vowel(char c)
{
    return c != '\0' && strchr("aeiouy", c) != NULL;
}

/* Contrôle de lisibilité : longueur, pas de 3 lettres identiques, pas de consonne doublée */
static int readable(const char *s)
{
    size_t n = strlen(s);
    if (n > MAX_LEN) {
        return 0;
    }
    for (size_t i = 0; i + 2 < n; i++) {
        char a = lw(s[i]);
        if (a == lw(s[i + 1]) && a == lw(s[i + 2])) {
            return 0;
        }
    }
    for (size_t i = 0; i + 1 < n; i++) {
        char a = lw(s[i]);
        if (a == lw(s[i + 1]) && !is_vowel(a)) {
            return 0;
        }
    }
    return 1;
}

int nation_name(const uint8_t mac[6], char *out, size_t cap)
{
    char b[BUF];
    int salt_ok = -1;

    for (unsigned salt = 0; salt < SALT_TRIES; salt++) {
        generate(mac, salt, b);
        if (readable(b)) {
            salt_ok = (int)salt;
            break;
        }
    }

    size_t n = strlen(b);
    if (n + 1 > cap) {
        return -2;
    }
    memcpy(out, b, n + 1);
    return salt_ok;
}
