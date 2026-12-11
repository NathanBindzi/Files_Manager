#ifdef _WIN32
    #define CLEAR_SCREEN() system("cls")

    #include "platform.h"
    #include <windows.h>
    #include <direct.h>
    #include <sys/stat.h>
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>

    struct PlatformDir
    {
        HANDLE handle;
        WIN32_FIND_DATAA find_data;
        int first_read;
    };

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
        snprintf(search_path, sizeof(search_path), "%s\\*", path);

        PlatformDir *pdir = malloc(size(PlatformDir));
        if(!pdir) return NULL;

        pdir->handle = FindFisrtFileA(search_path, &pdir->find_data);
        if(pdir->handle == INVALID_HANDLE_VALUE)
        {
            free(dir);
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

        strncpy(info->name, dir->find_data.cFileName, sizeof(info->name) -1);
        info->name[sizeof(info->name) - 1] = '\0';
        info->is_dir = (dir->find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;

        LARGE_INTEGER filesize;
        filesize.LowPart = dir->find_data.nFileSizeLow;
        filesize.HighPart = dir->find_data.nFileSizeHigh;
        info->size = (long)filesize.QuadPart;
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
        struct stat st;
        if(_stat(path, &st) != 0) return -1;

        info->is_dir = (st.st_mode & S_IFDIR) != 0;
        info->size = (long)st.st_size;
        info->mtime = st.st_mtime;
        return 0;
    }

    int platform_mkdir(const char *path)
    {
        return _mkdir(path);
    }

    int platform_rmdir(const char *path)
    {
        return _rmdir(path);
    }

    int platform_remove(const char *path)
    {
        return remove(path);
    }

    int platform_rename(const char *old_path, const char *new_path)
    {
        return rename(old_path, new_path);
    }
#else
    #define CLEAR_SCREEN() system("clear")

#endif