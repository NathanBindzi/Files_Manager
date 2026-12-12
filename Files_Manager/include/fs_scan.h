#include "file_ops.h"
#include "platform.h"
#include <stddef.h>
#include <time.h>
#include <limits.h>

#ifndef FS_SCAN_H
#define FS_SCAN_H

typedef struct {
    FileInfo *items;
    size_t count, capacity;
} FileList;

FileList fs_scan_list_current(void);
void fs_filelist_print(const FileList *list);
void fs_filelist_free(FileList *list);
void fs_scan_print_current(void);

#endif