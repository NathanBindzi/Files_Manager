#ifndef SEARCH_H
#define SEARCH_H

/* Filtre une FileList existante selon une regle (critere + motif) */
FileList search_by_rule(const FileList *src, const Rule *rule);

/* Raccourci : filtre une FileList par nom (insensible a la casse) */
FileList search_by_name(const FileList *src, const char *query);

/* Raccourci : filtre une FileList selon un critere et un motif texte */
FileList search_by_criterion(const FileList *src, Criterion criterion, const char *pattern);

#endif
