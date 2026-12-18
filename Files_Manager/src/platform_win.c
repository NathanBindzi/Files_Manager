#include "platform.h"

#include <windows.h>
#include <direct.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

struct PlatformDir
{
    HANDLE handle;
    WIN32_FIND_DATAA find_data;
    int first_read;
};

static time_t filetime_to_time_t(const FILETIME *ft)
{
    ULARGE_INTEGER u;
    u.LowPart = ft->dwLowDateTime;
    u.HighPart = ft->dwHighDateTime;

    if(u.QuadPart < 116444736000000000ULL) return 0;
    return (time_t)((u.QuadPart - 116444736000000000ULL) / 10000000ULL);
}

int platform_getcwd(char *buf, size_t size)
{
    return _getcwd(buf, (int)size) != NULL ? 0 : -1;
}

int platform_chdir(const char *path)
{
    return _chdir(path);
}

PlatformDir *platform_opendir(const char *path)
{
    char search_path[PLATFORM_PATH_MAX];
    int n = snprintf(search_path, sizeof(search_path), "%s\\*", path);
    if(n < 0 || (size_t)n >= sizeof(search_path)) return NULL;

    PlatformDir *pdir = malloc(sizeof(PlatformDir));
    if(!pdir) return NULL;

    pdir->handle = FindFirstFileA(search_path, &pdir->find_data);
    if(pdir->handle == INVALID_HANDLE_VALUE)
    {
        free(pdir);
        return NULL;
    }

    pdir->first_read = 1;
    return pdir;
}

int platform_readdir(PlatformDir *dir, FileInfo *info)
{
    if(!dir || !info) return -1;

    if(dir->first_read)
    {
        dir->first_read = 0;
    }
    else
    {
        if(!FindNextFileA(dir->handle, &dir->find_data))
        {
            return 0;
        }
    }

    strncpy(info->name, dir->find_data.cFileName, sizeof(info->name) - 1);
    info->name[sizeof(info->name) - 1] = '\0';
    info->is_dir = (dir->find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;

    ULARGE_INTEGER filesize;
    filesize.LowPart = dir->find_data.nFileSizeLow;
    filesize.HighPart = dir->find_data.nFileSizeHigh;
    info->size = (long)filesize.QuadPart;
    info->mtime = filetime_to_time_t(&dir->find_data.ftLastWriteTime);
    return 1;
}

void platform_closedir(PlatformDir *dir)
{
    if(dir)
    {
        FindClose(dir->handle);
        free(dir);
    }
}

int platform_stat(const char *path, FileInfo *info)
{
    struct _stat64 st;
    if(_stat64(path, &st) != 0) return -1;

    info->is_dir = (st.st_mode & _S_IFDIR) != 0;
    info->size = (long)st.st_size;
    info->mtime = (time_t)st.st_mtime;
    return 0;
}

int platform_mkdir(const char *path)
{
    return _mkdir(path);
}

/* Suppression récursive, comme la version POSIX */
int platform_rmdir(const char *path)
{
    char search_path[PLATFORM_PATH_MAX];
    int n = snprintf(search_path, sizeof(search_path), "%s\\*", path);
    if(n < 0 || (size_t)n >= sizeof(search_path)) return -1;

    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(search_path, &fd);
    if(h == INVALID_HANDLE_VALUE) return -1;

    int ret = 0;
    do
    {
        if(strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0)
            continue;

        char sub[PLATFORM_PATH_MAX];
        n = snprintf(sub, sizeof(sub), "%s\\%s", path, fd.cFileName);
        if(n < 0 || (size_t)n >= sizeof(sub)) { ret = -1; break; }

        if(fd.dwFileAttributes & FILE_ATTRIBUTE_READONLY)
            SetFileAttributesA(sub, fd.dwFileAttributes & ~FILE_ATTRIBUTE_READONLY);

        if(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            if(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
            {
                /* lien/jonction : on supprime le lien, pas son contenu */
                if(!RemoveDirectoryA(sub)) { ret = -1; break; }
            }
            else if(platform_rmdir(sub) != 0)
            {
                ret = -1;
                break;
            }
        }
        else if(!DeleteFileA(sub))
        {
            ret = -1;
            break;
        }
    } while(FindNextFileA(h, &fd));

    FindClose(h);
    if(ret != 0) return -1;

    return RemoveDirectoryA(path) ? 0 : -1;
}

int platform_remove(const char *path)
{
    return remove(path);
}

int platform_rename(const char *old_path, const char *new_path)
{
    return MoveFileExA(old_path, new_path,
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED) ? 0 : -1;
}

int platform_list_drives(char drives[][PLATFORM_PATH_MAX], int max_drives)
{
    if (!drives || max_drives <= 0) return 0;
    int count = 0;
    DWORD mask = GetLogicalDrives();

    for (int i = 0; i < 26 && count < max_drives; i++) {
        if (mask & (1 << i)) {
            snprintf(drives[count++], PLATFORM_PATH_MAX, "%c:\\", 'A' + i);
        }
    }
    return count;
}
