#ifndef CLASSIFY_H
#define CLASSIFY_H

#include "fs_scan.h"
#include "rules.h"

/* Applique un ensemble de regles sur la FileList courante.
 * Cree les dossiers cibles si necessaire et deplace les fichiers via fo_rename.
 * Retourne le nombre d'elements deplaces. */
int classify_apply_ruleset(const FileList *list, const RuleSet *set);

/* Rangement rapide utilisant ruleset_load_defaults (Images, Documents, Code, Archives).
 * Retourne le nombre de fichiers deplaces. */
int classify_auto_defaults(const FileList *list);

#endif
