#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "rules.h"

/* ---------- Helpers internes ---------- */

/* Comparaison insensible a la casse */
static int str_icmp(const char *a, const char *b)
{
    while (*a && *b) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

/* Recherche de sous-chaine insensible a la casse */
static int str_icontains(const char *haystack, const char *needle)
{
    if (!needle || !*needle) return 1;
    if (!haystack) return 0;

    size_t nlen = strlen(needle);
    for (const char *p = haystack; *p; p++) {
        size_t i = 0;
        while (i < nlen && p[i] &&
               tolower((unsigned char)p[i]) == tolower((unsigned char)needle[i])) {
            i++;
        }
        if (i == nlen) return 1;
    }
    return 0;
}

/* Parse une taille du type ">10M", "<500K", ">=1024", "2G" */
static int match_size_pattern(size_t file_size, const char *pattern)
{
    if (!pattern || !*pattern) return 0;

    const char *p = pattern;
    while (isspace((unsigned char)*p)) p++;

    char op[3] = { '=', '\0', '\0' };
    if (*p == '>' || *p == '<' || *p == '=') {
        op[0] = *p++;
        if (*p == '=') {
            op[1] = *p++;
        }
    }

    char *end = NULL;
    double val = strtod(p, &end);
    if (end == p) return 0;

    while (isspace((unsigned char)*end)) end++;
    char unit = (char)toupper((unsigned char)*end);

    size_t mult = 1;
    if (unit == 'K') mult = 1024ULL;
    else if (unit == 'M') mult = 1024ULL * 1024ULL;
    else if (unit == 'G') mult = 1024ULL * 1024ULL * 1024ULL;

    size_t target = (size_t)(val * (double)mult);

    if (strcmp(op, ">") == 0)  return file_size > target;
    if (strcmp(op, ">=") == 0) return file_size >= target;
    if (strcmp(op, "<") == 0)  return file_size < target;
    if (strcmp(op, "<=") == 0) return file_size <= target;
    return file_size == target;
}

/* Parse une date du type "<7d" (moins de 7 jours) ou ">01/12/2026" */
static int match_date_pattern(time_t mtime, const char *pattern)
{
    if (!pattern || !*pattern || mtime <= 0) return 0;

    const char *p = pattern;
    while (isspace((unsigned char)*p)) p++;

    char op = '=';
    if (*p == '>' || *p == '<' || *p == '=') {
        op = *p++;
    }
    while (isspace((unsigned char)*p)) p++;

    /* Format relatif en jours : ex. "<7d" ou ">30j" */
    char *end = NULL;
    long days = strtol(p, &end, 10);
    if (end != p && (*end == 'd' || *end == 'D' || *end == 'j' || *end == 'J')) {
        time_t now = time(NULL);
        double age_days = difftime(now, mtime) / 86400.0;
        if (op == '<') return age_days < (double)days;
        if (op == '>') return age_days > (double)days;
        return (long)age_days == days;
    }

    /* Format date absolue : JJ/MM/AAAA */
    int d = 0, m = 0, y = 0;
    if (sscanf(p, "%d/%d/%d", &d, &m, &y) == 3) {
        struct tm target_tm = { 0 };
        target_tm.tm_mday = d;
        target_tm.tm_mon  = m - 1;
        target_tm.tm_year = y - 1900;
        time_t target_time = mktime(&target_tm);
        if (target_time == (time_t)-1) return 0;

        if (op == '>') return mtime > target_time;
        if (op == '<') return mtime < target_time;

        /* Egalite au jour pres (fenetre de 24h) */
        return mtime >= target_time && mtime < (target_time + 86400);
    }

    return 0;
}

/* ---------- API publique ---------- */

void ruleset_init(RuleSet *set)
{
    if (!set) return;
    set->items = NULL;
    set->count = 0;
    set->capacity = 0;
}

void ruleset_free(RuleSet *set)
{
    if (!set) return;
    free(set->items);
    set->items = NULL;
    set->count = 0;
    set->capacity = 0;
}

int ruleset_add(RuleSet *set, Criterion criterion, const char *pattern, const char *dest_dir)
{
    if (!set || !pattern) return -1;

    if (set->count == set->capacity) {
        size_t new_cap = (set->capacity == 0) ? 8 : set->capacity * 2;
        Rule *grown = realloc(set->items, new_cap * sizeof(Rule));
        if (!grown) {
            perror("Erreur realloc ruleset");
            return -1;
        }
        set->items = grown;
        set->capacity = new_cap;
    }

    Rule *r = &set->items[set->count++];
    r->criterion = criterion;
    snprintf(r->pattern, sizeof(r->pattern), "%s", pattern);
    snprintf(r->dest_dir, sizeof(r->dest_dir), "%s", dest_dir ? dest_dir : "");
    return 0;
}

int ruleset_remove(RuleSet *set, size_t index)
{
    if (!set || index >= set->count) return -1;
    for (size_t i = index; i + 1 < set->count; i++) {
        set->items[i] = set->items[i + 1];
    }
    set->count--;
    return 0;
}

int rule_match(const Rule *rule, const FileInfo *item)
{
    if (!rule || !item) return 0;

    switch (rule->criterion) {
    case BY_EXT: {
        if (item->is_dir) return 0;
        const char *pat = rule->pattern;
        /* Ignore le point initial si l'utilisateur a tape ".pdf" ou "pdf" */
        if (pat[0] == '.') pat++;
        const char *ext = item->ext;
        if (ext[0] == '.') ext++;
        return str_icmp(ext, pat) == 0;
    }

    case BY_NAME:
        return str_icontains(item->name, rule->pattern);

    case BY_SIZE:
        if (item->is_dir) return 0;
        return match_size_pattern(item->size, rule->pattern);

    case BY_DATE:
        return match_date_pattern(item->mtime, rule->pattern);

    default:
        return 0;
    }
}

void ruleset_load_defaults(RuleSet *set)
{
    if (!set) return;
    /* Images */
    ruleset_add(set, BY_EXT, "png",  "Images");
    ruleset_add(set, BY_EXT, "jpg",  "Images");
    ruleset_add(set, BY_EXT, "jpeg", "Images");
    /* Documents */
    ruleset_add(set, BY_EXT, "pdf",  "Documents");
    ruleset_add(set, BY_EXT, "txt",  "Documents");
    ruleset_add(set, BY_EXT, "docx", "Documents");
    /* Code source */
    ruleset_add(set, BY_EXT, "c",    "Code");
    ruleset_add(set, BY_EXT, "h",    "Code");
    /* Archives */
    ruleset_add(set, BY_EXT, "zip",  "Archives");
    ruleset_add(set, BY_EXT, "tar",  "Archives");
}
