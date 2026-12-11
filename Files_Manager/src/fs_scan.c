#include <stdio.h>
#include "fs_scan.h"
#include "platform.h"

void fs_scan_list_current()
{
    char cwd[PLATFORM_PATH_MAX];
    if(platform_getcwd(cwd, sizeof(cwd)) == 0)
    {
        printf("\n=== Dossier actuel : %s ===\n", cwd);
    }

    PlatformDir *d = platform_opendir(".");
    if(!d)
    {
        perror("Erreur d'ouverture du dossier");
        return;
    }

    printf("%-30s | %-10s | %-15s\n", "Nom", "Type", "Taille (octets)");
    printf("--------------------------------------------------------------\n");

    FileInfo info;
    while(platform_readdir(d, &info) > 0)
    {
        if(info.is_dir)
        {
            printf("%-30s | %-10s | %-15s\n", info.name, "[DOSSIER]", "-");
        }
        else
        {
            printf("%-30s | %-10s | %-15ld\n", info.name, "Fichier", info.size);
        }
    }

    platform_closedir(d);
}