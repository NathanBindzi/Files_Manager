#include "fs_scan.h"
#include "file_ops.h"
#include "platform.h"

#ifndef CLI_H
#define CLI_H

/* ---------- Identifiants des icones PNG ---------- */

enum {
    ICON_PARENT = 0,
    ICON_REFRESH,
    ICON_NEW_DIR,
    ICON_NEW_FILE,
    ICON_COPY,
    ICON_CUT,
    ICON_PASTE,
    ICON_RENAME,
    ICON_DELETE,
    ICON_CLASSIFY,
    ICON_COUNT
};

/* ---------- Structures pour presse-papier et fenetres modales ---------- */

typedef struct {
    int active;
    int is_dir;
    int is_cut; /* 0 = Copier, 1 = Couper */
    char src_path[PLATFORM_PATH_MAX];
    char name[256];
} Clipboard;

typedef enum {
    POPUP_NONE = 0,
    POPUP_NEW_DIR,
    POPUP_NEW_FILE,
    POPUP_RENAME,
    POPUP_DELETE,
    POPUP_CLASSIFY,
    POPUP_DRIVES
} PopupType;

void cli_run();

#endif
