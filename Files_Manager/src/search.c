#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "platform.h"
#include "fs_scan.h"
#include "rules.h"
#include "search.h"

static int result_push(FileList *list, const FileInfo *entry)
{
    if (list->count == list->capacity) {
        size_t new_cap = (list->capacity == 0) ? 16 : list->capacity * 2;
        FileInfo *grown = realloc(list->items, new_cap * sizeof(FileInfo));
        if (!grown) {
            perror("Erreur realloc search");
            return -1;
        }
        list->items = grown;
        list->capacity = new_cap;
    }
    list->items[list->count++] = *entry;
    return 0;
}

FileList search_by_rule(const FileList *src, const Rule *rule)
{
    FileList out = { .items = NULL, .count = 0, .capacity = 0 };
    if (!src || !rule) return out;

    for (size_t i = 0; i < src->count; i++) {
        const FileInfo *item = &src->items[i];

        /* Ignore "." et ".." */
        if (strcmp(item->name, ".") == 0 || strcmp(item->name, "..") == 0) {
            continue;
        }

        if (rule_match(rule, item)) {
            if (result_push(&out, item) != 0) {
                fs_filelist_free(&out);
                break;
            }
        }
    }

    return out;
}

FileList search_by_name(const FileList *src, const char *query)
{
    Rule r;
    r.criterion = BY_NAME;
    snprintf(r.pattern, sizeof(r.pattern), "%s", query ? query : "");
    r.dest_dir[0] = '\0';
    return search_by_rule(src, &r);
}

FileList search_by_criterion(const FileList *src, Criterion criterion, const char *pattern)
{
    Rule r;
    r.criterion = criterion;
    snprintf(r.pattern, sizeof(r.pattern), "%s", pattern ? pattern : "");
    r.dest_dir[0] = '\0';
    return search_by_rule(src, &r);
}
