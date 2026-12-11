THEME : 
    
    DEVELOPPEMENT D'UN GESTIONNAIRE INTELLIGENT DE FICHIER : Concevoir une application permettant de gerer automatiquement les fichiers et dossiers d'un ordinateur. Le systeme devra assurer la creation, la copie, le deplacement, la suppression, la recherche et le classement des fichiers selon differents criteres.


NB : Pour le moment, l'architecture globale est deja definie, il ya deja un navigateur entre les differents dossier (ressencement via fs_san), on peut creer un fichier et un dossier, le deplacement et le renommage est deja possible, la suppression n'est possible que sur les fichiers et dossiers vides. 
    
# Tout ce qu'il reste a a accomplir pour produire une version presentable du projet. (surement pas complet)

IL S'AGIT de :
    - Ecriture des fonctions de recherche dans search.c/search.h
    - Ecriture des regles de classement rules.c/rules.h
    - La classification classify.c/classify.h
    - copie, suppression, ouverture de fichier (creation de nouveau processus) a completer dans file_ops.c/file_ops.h
    - Historique des actions (optionel) logger.c/logger.h
    - L'ajout d'interface graphique (SDL3 + nucklear) : n'est pas encore present dans l'architecture du projet