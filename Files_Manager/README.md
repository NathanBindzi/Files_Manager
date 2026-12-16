# GESTIONNAIRE INTELLIGENT DE FICHIERS EN C

FilesManager est un programmes qui permet d'explorer et de gere les fichiers et dossiers sur Windows, Linux et MacOS. Ce qui le rends intelligent c'est l'automatisation de certaines taches comme le tri, la classification des fichiers et tout ca selon differents criteres, etc.

*** pre-requis ***
1. Un compilateur (gcc)
2. CMake

*** Compilation et execution ***
1. Ouvrir votre terminale
2. Naviguer jusqu'a la racine de projet 
3. Compiler le projet avec Cmake

*** Windows ***
```bash
cmake -S . -B build -G Ninja
cmake --build build
```

*** Linux ***
``` bash
cmake .
make
```
4. Si tout s'est bien deroule, executer :
``` bash
./FilesManager
```
5. Tester les fonctionnalites


*** Architecture ***
```bash
 - FilesManager
    |_ include/             les fihciers d'entete (headers *.h)
        |_ classify.h 
        | ......
        |_ search.h
    |_ src
        |_ classify.c       systeme de classement des fichiers
        |_ cli.c            point d'entrer de l'application
        |_ file_ops.c       operations sur les fichiers et dossiers
        |_ logger.c         historique des actions (optionel)
        |_ main.c           
        |_ platform_posix.c   fichier pour les apples systemes Linux ou MacOS
        |_ platfrom_win.c       fichier pour les appels systemes Windows
        |_ rules.c              definition des regles de classemnt, de tri ou de recherche
        |_ search.c             fonctions de recherche
    |_ CMakeLists.txt           fichier de build
    |_ README.md                fichier readme
```
   

   
