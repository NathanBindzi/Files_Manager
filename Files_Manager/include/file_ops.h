#include <errno.h>
#include <dirent.h>
#include <string.h>
#include <sys/stat.h>


#ifndef FILE_OPS_H
#define FILE_OPS_H

void fo_change_dir(const char *chemin);
void fo_create_dir(const char *nom);
void fo_create_file(const char *nom);
int fo_copy_file(const char *src_path, const char *dst_path);
int fo_copy_dir(const char *src_dir, const char *dst_dir);
void fo_delete(const char *nom);
void fo_rename(const char *ancien, const char *nouveau);

void fo_open_file(const char *chemin);

#endif