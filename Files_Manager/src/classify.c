#include <stdio.h>
#include <string.h>
#include "classify.h"
#include "file_ops.h"
#include "platform.h"

/* Cree le dossier de destination uniquement s'il n'existe pas encore */
static int ensure_dir_exists(const char *dir_path)
{
    FileInfo info;
    if (platform_stat(dir_path, &info) == 0) {
        return info.is_dir ? 0 : -1;
    }
    fo_create_dir(dir_path);
    return (platform_stat(dir_path, &info) == 0 && info.is_dir) ? 0 : -1;
}

int classify_apply_ruleset(const FileList *list, const RuleSet *set)
{
    if (!list || !set || set->count == 0) return 0;

    int moved_count = 0;

    for (size_t i = 0; i < list->count; i++) {
        const FileInfo *item = &list->items[i];

        /* On ne deplace pas les dossiers ni "." / ".." */
        if (item->is_dir || strcmp(item->name, ".") == 0 || strcmp(item->name, "..") == 0) {
            continue;
        }

        for (size_t r = 0; r < set->count; r++) {
            const Rule *rule = &set->items[r];
            if (rule->dest_dir[0] == '\0') continue;

            if (rule_match(rule, item)) {
                if (ensure_dir_exists(rule->dest_dir) != 0) {
                    break;
                }

                char dst_path[PLATFORM_PATH_MAX];
                snprintf(dst_path, sizeof(dst_path), "%s/%s", rule->dest_dir, item->name);

                /* Evite d'ecraser un fichier deja present dans la destination */
                FileInfo existing;
                if (platform_stat(dst_path, &existing) == 0) {
                    fprintf(stderr, "Ignore (existe deja) : %s\n", dst_path);
                    break;
                }

                fo_rename(item->name, dst_path);
                moved_count++;
                break; /* Passe au fichier suivant des qu'une regle s'est appliquee */
            }
        }
    }

    return moved_count;
}

int classify_auto_defaults(const FileList *list)
{
    RuleSet defaults;
    ruleset_init(&defaults);
    ruleset_load_defaults(&defaults);

    int moved = classify_apply_ruleset(list, &defaults);

    ruleset_free(&defaults);
    return moved;
}
