#ifndef RULES_H
#define RULES_H

#include <stddef.h>
#include "fs_scan.h"
#include "platform.h"

typedef enum {
    BY_EXT,
    BY_SIZE,
    BY_DATE,
    BY_NAME
} Criterion;

typedef struct {
    Criterion criterion;
    char pattern[64];
    char dest_dir[PLATFORM_PATH_MAX];
} Rule;

typedef struct {
    Rule *items;
    size_t count;
    size_t capacity;
} RuleSet;

/* Gestion d'un ensemble de regles (RuleSet) */
void ruleset_init(RuleSet *set);
void ruleset_free(RuleSet *set);
int  ruleset_add(RuleSet *set, Criterion criterion, const char *pattern, const char *dest_dir);
int  ruleset_remove(RuleSet *set, size_t index);

/* Evalue si un fichier/dossier correspond a une regle (retourne 1 si vrai, 0 sinon) */
int  rule_match(const Rule *rule, const FileInfo *item);

/* Charge un jeu de regles par defaut utiles (Images, Documents, Code, Archives...) */
void ruleset_load_defaults(RuleSet *set);

#endif
