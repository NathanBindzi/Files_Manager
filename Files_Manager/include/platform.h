#include <stddef.h>
#include <time.h>

#ifndef PLATFORM_H
#define PLATFORM_H

#define PLATFORM_PATH_MAX 4096

typedef struct PlatformDir PlatformDir;

typedef struct 
{
    char path[PLATFORM_PATH_MAX];
    char name[256];
    char ext[30];
    size_t size;
    time_t mtime;
    int is_dir;
} FileInfo;

// Navigation et parcours 
int platform_getcwd(char *buf, size_t size);
int platform_chdir(const char *path);
PlatformDir *platform_opendir(const char *path);
int platform_readdir(PlatformDir *dir, FileInfo *info);
void platform_closedir(PlatformDir *dir);

// Operations sur les fichiers et dossiers
int platform_stat(const char *path, FileInfo *info);
int platform_mkdir(const char *path);
int platform_rmdir(const char *path);
int platform_remove(const char *path);
int platform_rename(const char *old_path, const char *new_path);
int platform_list_drives(char drives[][PLATFORM_PATH_MAX], int max_drives);


#endif 
