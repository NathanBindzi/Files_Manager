#include <stdio.h>
#include <errno.h>
#include "file_ops.h"
#include "platform.h"

// chemin PLATFORM_PATH_MAX
void fo_change_dir(const char *chemin)
{
    if(platform_chdir(chemin) != 0)
    {
        perror("Impossoble d'acceder au dossier");
    }
}

// nom 256
void fo_create_dir(const char *nom)
{
    if(platform_mkdir(nom) == 0)
    {
        printf("Dossier '%s' cree avec succes.\n", nom);
    }
    else
    {
        perror("Erreur lors de la creation du dossier.");
    }
}

// nom 256
void fo_create_file(const char *nom)
{
    FILE *f = fopen(nom, "w");
    if(f != NULL)
    {
        fclose(f);
        printf("Fichier '%s' cree avec success.\n", nom);
    }
    else
    {
        perror("Erreur lors de la creation du fichier");
    }
}

// nom 256
void fo_delete(const char *nom)
{
    FileInfo info;

    if(platform_stat(nom, &info) != 0)
    {
        perror("Element introuvable");
        return;
    }

    if(info.is_dir)
    {
        if(platform_rmdir(nom) == 0)
        {
            printf("Dossier supprime.\n");
        }
        else
        {
            perror("Erreur le dossier doit etre vide");
        }
    }
    else
    {
        if(platform_remove(nom) == 0)
        {
            printf("Fichier supprime.\n");
        }
        else
        {
            perror("Erreur lors la suppression du fichier");
        }
    }
}

void fo_rename(const char *ancien, const char *nouveau)
{
    /* 1. Tentative rapide sur la meme partition */
    if (platform_rename(ancien, nouveau) == 0) {
        printf("Element renomme/deplace avec succes.\n");
        return;
    }

    /* 2. Repli inter-disques (ex. C:\ vers E:\) : Copie + Suppression */
    FileInfo info;
    if (platform_stat(ancien, &info) != 0) {
        fprintf(stderr, "Erreur : source introuvable (%s)\n", ancien);
        return;
    }

    /* Evite d'ecraser un element deja existant si rename a echoue pour cette raison */
    FileInfo dst_check;
    if (platform_stat(nouveau, &dst_check) == 0) {
        fprintf(stderr, "Erreur : la destination existe deja (%s)\n", nouveau);
        return;
    }

    int copy_res = info.is_dir ? fo_copy_dir(ancien, nouveau)
                               : fo_copy_file(ancien, nouveau);

    if (copy_res == 0) {
        fo_delete(ancien);
        printf("Element deplace entre partitions avec succes.\n");
    } else {
        fprintf(stderr, "Erreur lors du deplacement inter-partitions de '%s' vers '%s'.\n", ancien, nouveau);
    }
}


int fo_copy_file(const char *src_path, const char *dst_path) {
    FILE *src = fopen(src_path, "rb");
    if (!src) {
        perror("Erreur ouverture source");
        return -1;
    }

    FILE *dst = fopen(dst_path, "wb");
    if (!dst) {
        perror("Erreur ouverture destination");
        fclose(src);
        return -1;
    }

    unsigned char buffer[4096];
    size_t lus;
    while ((lus = fread(buffer, 1, sizeof(buffer), src)) > 0) {
        if (fwrite(buffer, 1, lus, dst) != lus) {
            perror("Erreur écriture destination");
            fclose(src);
            fclose(dst);
            return -1;
        }
    }

    fclose(src);
    fclose(dst);
    return 0;
}

int fo_copy_dir(const char *src_dir, const char *dst_dir) {
    struct stat st;
    if (stat(src_dir, &st) != 0 || !S_ISDIR(st.st_mode)) {
        perror("Source invalide");
        return -1;
    }

    if (platform_mkdir(dst_dir) != 0 && errno != EEXIST) {
        perror("Erreur mkdir");
        return -1;
    }

    DIR *dir = opendir(src_dir);
    if (!dir) {
        perror("Erreur opendir");
        return -1;
    }

    struct dirent *entree;
    char chemin_src[1024];
    char chemin_dst[1024];

    while ((entree = readdir(dir)) != NULL) {
        if (strcmp(entree->d_name, ".") == 0 || strcmp(entree->d_name, "..") == 0) {
            continue;
        }

        snprintf(chemin_src, sizeof(chemin_src), "%s/%s", src_dir, entree->d_name);
        snprintf(chemin_dst, sizeof(chemin_dst), "%s/%s", dst_dir, entree->d_name);

        if (stat(chemin_src, &st) != 0) {
            perror("Erreur stat");
            closedir(dir);
            return -1;
        }

        if (S_ISDIR(st.st_mode)) {
            if (fo_copy_dir(chemin_src, chemin_dst) != 0) {
                closedir(dir);
                return -1;
            }
        } else {
            if (fo_copy_file(chemin_src, chemin_dst) != 0) {
                closedir(dir);
                return -1;
            }
        }
    }

    closedir(dir);
    return 0;
}

#include <SDL3/SDL.h>

void fo_open_file(const char *chemin)
{
    if (!chemin || !*chemin) return;

    char url[PLATFORM_PATH_MAX * 2];
    size_t pos = 0;

    /* Prefixage en URL locale (file:///home/... sur Linux, file:///C:/... sur Windows) */
    if (chemin[0] == '/') {
        pos = (size_t)snprintf(url, sizeof(url), "file://");
    } else {
        pos = (size_t)snprintf(url, sizeof(url), "file:///");
    }

    for (size_t i = 0; chemin[i] != '\0' && pos + 4 < sizeof(url); i++) {
        unsigned char c = (unsigned char)chemin[i];
        if (c == '\\') {
            url[pos++] = '/';
        } else if (c == ' ') {
            url[pos++] = '%';
            url[pos++] = '2';
            url[pos++] = '0';
        } else {
            url[pos++] = (char)c;
        }
    }
    url[pos] = '\0';

    if (!SDL_OpenURL(url)) {
        fprintf(stderr, "Impossible d'ouvrir le fichier '%s' : %s\n", chemin, SDL_GetError());
    }
}
