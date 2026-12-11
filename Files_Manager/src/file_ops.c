#include <stdio.h>
#include "file_ops.h"
#include "platform.h"

void fo_change_dir()
{
    char chemin[PLATFORM_PATH_MAX];
    printf("Entrez le nom du dossier (ou '..' pour revenir en arriere) : ");
    scanf("%255s", chemin);

    if(platform_chdir(chemin) != 0)
    {
        perror("Impossoble d'acceder au dossier");
    }
}

void fo_create_dir()
{
    char nom[256];
    printf("Nom du nouveau dossier : ");
    scanf("%255s", nom);

    if(platform_mkdir(nom) == 0)
    {
        printf("Dossier '%s' cree avec succes.\n", nom);
    }
    else
    {
        perror("Erreur lors de la creation du dossier.");
    }
}

void fo_create_file()
{
    char nom[256];
    printf("Nom du nouveau fichier : ");
    scanf("%255s", nom);

    FILE *f = fopen(nom, "w");
    if(f != NULL)
    {
        fclose(f);
        printf("Fichier '%s' cree avec success.\n", nom);
    }
    else
    {
        perror("Erreur lors de la creation du fichier");
    }
}

void fo_delete()
{
    char nom[256];
    FileInfo info;
    printf("Nom du fichier ou dossier vide a supprimer : ");
    scanf("%255s", nom);

    if(platform_stat(nom, &info) != 0)
    {
        perror("Element introuvable");
        return;
    }

    if(info.is_dir)
    {
        if(platform_rmdir(nom) == 0)
        {
            printf("Dossier supprime.\n");
        }
        else
        {
            perror("Erreur le dossier doit etre vide");
        }
    }
    else
    {
        if(platform_remove(nom) == 0)
        {
            printf("Fichier supprime.\n");
        }
        else
        {
            perror("Erreur lors la suppression du fichier");
        }
    }
}

void fo_rename()
{
    char ancien[256], nouveau[256];
    printf("Nom actuel : ");
    scanf("%255s", ancien);
    printf("Nouveau nom : ");
    scanf("%255s", nouveau);

    if(platform_rename(ancien, nouveau) == 0)
    {
        printf("Element renomer avec succes.\n");
    }
    else
    {
        perror("Error lors du renommage");
    }
}



