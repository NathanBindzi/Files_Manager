#include "file_ops.h"
#include "platform.h"

#ifndef FS_SCAN_H
#define FS_SCAN_H

typedef struct 
{
    FileInfo *items;
    size_t count, capacity;
} FileList;

void fs_scan_list_current();

#endif