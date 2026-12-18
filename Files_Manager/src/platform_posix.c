#include "platform.h"
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct PlatformDir 
{
    DIR *handle;
    char base_path[PLATFORM_PATH_MAX];
};

int platform_getcwd(char *buf, size_t size)
{
    return getcwd(buf, size) != NULL ? 0 : -1;
}


int platform_chdir(const char *path)
{
    return chdir(path);
}

PlatformDir *platform_opendir(const char *path)
{
    DIR *d = opendir(path);
    if(!d) return NULL;

    PlatformDir *pdir = malloc(sizeof(PlatformDir));
    if(!pdir)
    {
        closedir(d);
        return NULL;
    }

    pdir->handle = d;
    strncpy(pdir->base_path, path, PLATFORM_PATH_MAX - 1);
    pdir->base_path[PLATFORM_PATH_MAX - 1] = '\0';
    return pdir;
}

int platform_readdir(PlatformDir *dir, FileInfo *info)
{
    if(!dir || !info) return -1;

    struct dirent *entry = readdir(dir->handle);
    if(!entry) return 0;

    strncpy(info->name, entry->d_name, sizeof(info->name) -1);
    info->name[sizeof(info->name) - 1] = '\0';

    char full_path[PLATFORM_PATH_MAX];
    int n = snprintf(full_path, sizeof(full_path), "%s/%s", dir->base_path, entry->d_name);
    if(n < 0 || (size_t)n >= sizeof(full_path)) return - 1;

    platform_stat(full_path, info);

    return 1;
}

void platform_closedir(PlatformDir *dir)
{
    if(dir)
    {
        closedir(dir->handle);
        free(dir);
    }
}

int platform_stat(const char *path, FileInfo *info)
{
    struct stat st;
    if(stat(path, &st) != 0) return -1;

    info->is_dir = S_ISDIR(st.st_mode) ? 1 : 0;
    info->size = (long)st.st_size;
    info->mtime = st.st_mtime;
    return 0;
}

int platform_mkdir(const char *path)
{
    return mkdir(path, 0755);
}

int platform_rmdir(const char *chemin)
{
    DIR *dir = opendir(chemin);
    if (!dir) {
        perror("Erreur opendir");
        return -1;
    }

    struct dirent *entree;
    char sous_chemin[PLATFORM_PATH_MAX];

    while ((entree = readdir(dir)) != NULL) {
        if (strcmp(entree->d_name, ".") == 0 || strcmp(entree->d_name, "..") == 0) {
            continue;
        }

        snprintf(sous_chemin, sizeof(sous_chemin), "%s/%s", chemin, entree->d_name);

        struct stat st;
        if (lstat(sous_chemin, &st) != 0) {
            perror("Erreur lstat");
            closedir(dir);
            return -1;
        }

        if (S_ISDIR(st.st_mode)) {
            if (platform_rmdir(sous_chemin) != 0) {
                closedir(dir);
                return -1;
            }
        } else {
            if (unlink(sous_chemin) != 0) {
                perror("Erreur unlink");
                closedir(dir);
                return -1;
            }
        }
    }

    closedir(dir);

    if (rmdir(chemin) != 0) {
        perror("Erreur rmdir");
        return -1;
    }

    return 0;
}

int platform_remove(const char *path)
{
    return remove(path);
}

int platform_rename(const char *old_path, const char *new_path)
{
    return rename(old_path, new_path);
}

int platform_list_drives(char drives[][PLATFORM_PATH_MAX], int max_drives)
{
    if (!drives || max_drives <= 0) return 0;
    int count = 0;

    /* 1. Racine du systeme */
    snprintf(drives[count++], PLATFORM_PATH_MAX, "/");

    /* 2. Dossier personnel (HOME) */
    const char *home = getenv("HOME");
    if (home && home[0] != '\0' && count < max_drives) {
        snprintf(drives[count++], PLATFORM_PATH_MAX, "%s", home);
    }

    /* 3. Partitions et disques externes montes dans /proc/mounts */
    FILE *f = fopen("/proc/mounts", "r");
    if (f) {
        char dev[256], mnt[PLATFORM_PATH_MAX], fstype[64];
        while (count < max_drives && fscanf(f, "%255s %4095s %63s %*[^\n]\n", dev, mnt, fstype) == 3) {
            /* Filtre les points de montage utilisateur (/media, /mnt, /run/media) */
            if (strncmp(mnt, "/media/", 7) == 0 ||
                strncmp(mnt, "/mnt/", 5) == 0 ||
                strncmp(mnt, "/run/media/", 11) == 0) {

                /* Decodage des espaces encodes en \040 par /proc/mounts */
                char clean_mnt[PLATFORM_PATH_MAX];
                size_t j = 0;
                for (size_t i = 0; mnt[i] != '\0' && j + 1 < sizeof(clean_mnt); i++) {
                    if (mnt[i] == '\\' && mnt[i+1] == '0' && mnt[i+2] == '4' && mnt[i+3] == '0') {
                        clean_mnt[j++] = ' ';
                        i += 3;
                    } else {
                        clean_mnt[j++] = mnt[i];
                    }
                }
                clean_mnt[j] = '\0';

                /* Evite les doublons */
                int exists = 0;
                for (int k = 0; k < count; k++) {
                    if (strcmp(drives[k], clean_mnt) == 0) {
                        exists = 1;
                        break;
                    }
                }
                if (!exists) {
                    snprintf(drives[count++], PLATFORM_PATH_MAX, "%s", clean_mnt);
                }
            }
        }
        fclose(f);
    }

    return count;
}
