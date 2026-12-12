#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fs_scan.h"
#include "platform.h"

// Liberation memeoire
void fs_filelist_free(FileList *list) {
    if (!list) return;
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

// Ajout d'element
static int filelist_push(FileList *list, const FileInfo *entry)
{
    if (list->count == list->capacity)
    {
    size_t new_cap = (list->capacity == 0) ? 16 : list->capacity * 2;
    FileInfo *grown = realloc(list->items, new_cap * sizeof(FileInfo));
    if (!grown)
    {
        perror("Erreur d'allocation memoire (realloc)");
        return -1;
    }
    list->items = grown;
    list->capacity = new_cap;
    }
    list->items[list->count++] = *entry;
    return 0;
}

// Remove l'extension
static void extract_ext(const char *name, char *ext_out, size_t ext_size)
{
    ext_out[0] = '\0';
    if (!name || strcmp(name, ".") == 0 || strcmp(name, "..") == 0) return;
    const char *dot = strrchr(name, '.');

    // Ignore les fichiers cachés commencant par un seul point
    if (dot && dot != name)
    {
        snprintf(ext_out, ext_size, "%s", dot);
    }
}
/* Scanne le dossier courant et retourne une FileList */
FileList fs_scan_list_current(void)
{
    FileList list = { .items = NULL, .count = 0, .capacity = 0 };
    char cwd[PLATFORM_PATH_MAX];

    if (platform_getcwd(cwd, sizeof(cwd)) != 0)
    {
        snprintf(cwd, sizeof(cwd), ".");
    }

    PlatformDir *d = platform_opendir(".");
    if (!d) 
    {
        perror("Erreur d'ouverture du dossier");
        return list;
    }

    FileInfo pinfo;
    while (platform_readdir(d, &pinfo) > 0)
    {
        FileInfo item;
        memset(&item, 0, sizeof(item));

        int n = snprintf(item.name, sizeof(item.name), "%s", pinfo.name);
        int k = snprintf(item.path, sizeof(item.path), "%s/%s", cwd, pinfo.name);
        
        item.size = pinfo.size;
        item.mtime = pinfo.mtime;
        item.is_dir = pinfo.is_dir ? 1 : 0;

        if (!item.is_dir)
        {
            extract_ext(item.name, item.ext, sizeof(item.ext));
        }

        if (filelist_push(&list, &item) != 0)
        {
            fs_filelist_free(&list);
            break;
        }
    }

    platform_closedir(d);
    return list;
}

// Affiche une FileList existante 
void fs_filelist_print(const FileList *list)
{
    if (!list) return;
    char cwd[PLATFORM_PATH_MAX];

    if (platform_getcwd(cwd, sizeof(cwd)) == 0)
    {
        printf("\n=== Dossier actuel : %s ===\n", cwd);}
        printf("%-30s | %-10s | %-15s\n", "Nom", "Type", "Taille (octets)");
        printf("-------------------------------------------------------------\n");

        for (size_t i = 0; i < list->count; i++)
        {
            const FileInfo *item = &list->items[i];

            if (item->is_dir)
            {
                printf("%-30s | %-10s | %-15s\n", item->name, "[DOSSIER]", "-");
            } else
            {
                printf("%-30s | %-10s | %-15zu\n", item->name, "Fichier", item->size);
            }
        }
    }

// Appelle le scan du dossier courant puis affiche la FileList
void fs_scan_print_current(void)
{
    FileList list = fs_scan_list_current();
    fs_filelist_print(&list);
    fs_filelist_free(&list);
}