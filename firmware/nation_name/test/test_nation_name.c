/*
 * Vecteurs de test de docs/spec-noms-nations.md (hôte, sans ESP-IDF).
 */
#include <stdio.h>
#include <string.h>

#include "nation_name.h"

struct vec {
    uint8_t mac[6];
    const char *name;
    int salt;
};

static const struct vec VEC[] = {
    {{0x90, 0xDA, 0x72, 0x74, 0x54, 0xEC}, "Varsanance", 0},
    {{0x90, 0xDA, 0x72, 0x74, 0x64, 0x00}, "Puzolon",    0},
    {{0x90, 0xDA, 0x72, 0x74, 0x5D, 0x30}, "Prisoumine", 0},
    {{0x90, 0xDA, 0x72, 0x74, 0x4F, 0xF4}, "Jelfelnur",  0},
    {{0x90, 0xDA, 0x72, 0x74, 0x6C, 0x60}, "Maibrerine", 1},
    {{0x90, 0xDA, 0x72, 0x74, 0x66, 0x20}, "Mergel",     1},
};

int main(void)
{
    int fails = 0;

    for (size_t i = 0; i < sizeof VEC / sizeof VEC[0]; i++) {
        char out[32];
        int salt = nation_name(VEC[i].mac, out, sizeof out);
        int ok = strcmp(out, VEC[i].name) == 0 && salt == VEC[i].salt;
        printf("%s %-12s salt=%d (attendu %s, salt %d)\n",
               ok ? "ok  " : "FAIL", out, salt, VEC[i].name, VEC[i].salt);
        if (!ok) {
            fails++;
        }
    }

    /* déterminisme : même MAC, même nom */
    char a[32], b[32];
    nation_name(VEC[0].mac, a, sizeof a);
    nation_name(VEC[0].mac, b, sizeof b);
    if (strcmp(a, b) != 0) {
        puts("FAIL déterminisme");
        fails++;
    }

    /* buffer trop petit : doit refuser sans écrire */
    char small[4];
    if (nation_name(VEC[0].mac, small, sizeof small) != -2) {
        puts("FAIL buffer trop petit");
        fails++;
    }

    if (fails) {
        printf("%d échec(s)\n", fails);
        return 1;
    }
    puts("tous les tests passent");
    return 0;
}
