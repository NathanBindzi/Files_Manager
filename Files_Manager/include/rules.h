#include "fs_scan.h"

#ifndef RULES_H
#define RULES_H

typedef enum {BY_EXT, BY_SIZE, BY_DATE, BY_NAME} Criterion;

typedef struct 
{
    Criterion criterion;
    char pattern[64];
    char dest_dir[PLATFORM_PATH_MAX];
} Rule;

#endif