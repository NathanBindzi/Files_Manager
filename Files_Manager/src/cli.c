#include <stdio.h>
#include "cli.h"
#include "fs_scan.h"
#include "file_ops.h"

void cli_run()
{
    int choix;

    while(1)
    {
        fs_scan_print_current();
        printf("\nActions disponibles : \n");
        printf("1. ouvrir un dossier \n");
        printf("2. Creer un dossier \n");
        printf("3. Creer un fichier \n");
        printf("4. Renommer / Deplacer \n");
        printf("5. Supprimer \n");
        printf("0. Quitter\n");
        printf("Choix : ");

        if(scanf("%d", &choix) != 1)
        {
            while(getchar() != '\n');
            continue;
        }

        switch (choix)
        {
            case 1 : fo_change_dir(); break;
            case 2 : fo_create_dir(); break;
            case 3 : fo_create_file(); break;
            case 4 : fo_rename(); break;
            case 5 : fo_delete(); break;
            case 0 : printf("Fermeture......\n");return;
            default: printf("Choix invalide.\n");
        }
    }
}