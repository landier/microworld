/*
 * Nom déterministe d'une nation, dérivé de son adresse MAC.
 * Spec : docs/spec-noms-nations.md
 *
 * Indépendant de l'ESP-IDF : le firmware fournit les 6 octets de la MAC.
 */
#ifndef NATION_NAME_H
#define NATION_NAME_H

#include <stddef.h>
#include <stdint.h>

/*
 * Écrit le nom dans `out` (terminé par '\0').
 * Retourne le salt retenu (0..19), -1 si aucun essai n'a passé le contrôle
 * de lisibilité (le nom du dernier essai est alors écrit), ou -2 si `cap`
 * est trop petit.
 */
int nation_name(const uint8_t mac[6], char *out, size_t cap);

#endif /* NATION_NAME_H */
