#include <stdio.h>
#include <string.h>
#include <time.h>
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include "cli.h"
#include "fs_scan.h"
#include "file_ops.h"
#include "platform.h"
#include "rules.h"
#include "search.h"
#include "classify.h"

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include "nuklear.h"

#define WIN_W 1080
#define WIN_H 920
#define FONT_SCALE 1.0f /* Essaie 1.5f (12px) ou 2.0f (16px) */
#define CHAR_SIZE (SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * FONT_SCALE)
#define DOUBLE_CLICK_MS 400

/* ---------- Police : on utilise la police de debug de SDL3 ---------- */

static float text_width(nk_handle h, float height, const char *text, int len)
{
    (void)h; (void)height; (void)text;
    return (float)(len * CHAR_SIZE);
}

/* ---------- Rendu : on traduit les commandes Nuklear en appels SDL ---------- */

static void set_color(SDL_Renderer *r, struct nk_color c)
{
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

static void apply_theme(struct nk_context *ctx)
{
    /* Fond de la fenetre principale (bleu nuit tres sombre) */
    ctx->style.window.fixed_background = nk_style_item_color(nk_rgb(24, 28, 36));
    ctx->style.window.border_color     = nk_rgb(55, 65, 81);

    /* Barre de titre */
    ctx->style.window.header.normal       = nk_style_item_color(nk_rgb(35, 42, 54));
    ctx->style.window.header.active       = nk_style_item_color(nk_rgb(45, 55, 72));
    ctx->style.window.header.label_normal = nk_rgb(220, 225, 235);
    ctx->style.window.header.label_active = nk_rgb(255, 255, 255);

    /* Texte general */
    ctx->style.text.color = nk_rgb(210, 218, 226);

    /* Style par defaut des boutons */
    ctx->style.button.normal      = nk_style_item_color(nk_rgb(40, 46, 58));
    ctx->style.button.hover       = nk_style_item_color(nk_rgb(58, 68, 86));
    ctx->style.button.active      = nk_style_item_color(nk_rgb(75, 90, 115));
    ctx->style.button.text_normal = nk_rgb(230, 235, 240);
    ctx->style.button.text_hover  = nk_rgb(255, 255, 255);
    ctx->style.button.text_active = nk_rgb(255, 255, 255);
    ctx->style.button.rounding    = 4.0f;

    /* Champs de saisie texte */
    ctx->style.edit.normal        = nk_style_item_color(nk_rgb(18, 22, 28));
    ctx->style.edit.hover         = nk_style_item_color(nk_rgb(22, 27, 35));
    ctx->style.edit.active        = nk_style_item_color(nk_rgb(26, 32, 42));
    ctx->style.edit.text_normal   = nk_rgb(255, 255, 255);
    ctx->style.edit.text_active   = nk_rgb(255, 255, 255);
    ctx->style.edit.cursor_normal = nk_rgb(255, 255, 255);
}

static void render(SDL_Renderer *r, struct nk_context *ctx)
{
    const struct nk_command *cmd;

    SDL_SetRenderClipRect(r, NULL);
    SDL_SetRenderDrawColor(r, 30, 30, 30, 255);
    SDL_RenderClear(r);

    nk_foreach(cmd, ctx) {
        switch (cmd->type) {

        case NK_COMMAND_SCISSOR: {
            const struct nk_command_scissor *c = (const void *)cmd;
            SDL_Rect clip = { c->x, c->y, c->w, c->h };
            SDL_SetRenderClipRect(r, &clip);
        } break;

        case NK_COMMAND_LINE: {
            const struct nk_command_line *c = (const void *)cmd;
            set_color(r, c->color);
            SDL_RenderLine(r, c->begin.x, c->begin.y, c->end.x, c->end.y);
        } break;

        case NK_COMMAND_RECT: {
            const struct nk_command_rect *c = (const void *)cmd;
            SDL_FRect rc = { c->x, c->y, c->w, c->h };
            set_color(r, c->color);
            SDL_RenderRect(r, &rc);
        } break;

        case NK_COMMAND_RECT_FILLED: {
            const struct nk_command_rect_filled *c = (const void *)cmd;
            SDL_FRect rc = { c->x, c->y, c->w, c->h };
            set_color(r, c->color);
            SDL_RenderFillRect(r, &rc);
        } break;

        case NK_COMMAND_CIRCLE_FILLED: {
            const struct nk_command_circle_filled *c = (const void *)cmd;
            SDL_FRect rc = { c->x, c->y, c->w, c->h };
            set_color(r, c->color);
            SDL_RenderFillRect(r, &rc);
        } break;

        case NK_COMMAND_IMAGE: {
            const struct nk_command_image *c = (const void *)cmd;
            SDL_Texture *tex = (SDL_Texture *)c->img.handle.ptr;
            if (tex) {
                SDL_FRect dst = { (float)c->x, (float)c->y, (float)c->w, (float)c->h };
                SDL_RenderTexture(r, tex, NULL, &dst);
            }
        } break;

        case NK_COMMAND_TEXT: {
            const struct nk_command_text *c = (const void *)cmd;
            char buf[256];
            int n = c->length < 255 ? c->length : 255;
            memcpy(buf, c->string, n);
            buf[n] = '\0';

            set_color(r, c->foreground);
            SDL_SetRenderScale(r, FONT_SCALE, FONT_SCALE);

            float x = c->x / FONT_SCALE;
            float y = (c->y + (c->height - CHAR_SIZE) / 2.0f) / FONT_SCALE;
            SDL_RenderDebugText(r, x, y, buf);

            SDL_SetRenderScale(r, 1.0f, 1.0f);
        } break;

        default:
            break;
        }
    }
    SDL_RenderPresent(r);
}

/* Chargement d'une icone PNG via SDL3_image */
static SDL_Texture *load_icon_png(SDL_Renderer *r, const char *path)
{
    SDL_Texture *tex = IMG_LoadTexture(r, path);
    if (!tex) {
        fprintf(stderr, "Avertissement : impossible de charger %s (%s)\n", path, SDL_GetError());
        return NULL;
    }
    SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_LINEAR);
    return tex;
}

/* Formatage lisible de la date de modification (mtime) */
static void format_mtime(time_t mtime, char *buf, size_t buf_size)
{
    if (mtime <= 0) {
        snprintf(buf, buf_size, "--/--/---- --:--");
        return;
    }
    struct tm *tm_info = localtime(&mtime);
    if (!tm_info || strftime(buf, buf_size, "%d/%m/%Y %H:%M", tm_info) == 0) {
        snprintf(buf, buf_size, "--/--/---- --:--");
    }
}

/* Formatage lisible de la taille (o, Ko, Mo, Go) */
static void format_size(size_t size, char *buf, size_t buf_size)
{
    if (size < 1024) {
        snprintf(buf, buf_size, "%zu o", size);
    } else if (size < 1024 * 1024) {
        snprintf(buf, buf_size, "%.1f Ko", size / 1024.0);
    } else if (size < 1024 * 1024 * 1024) {
        snprintf(buf, buf_size, "%.1f Mo", size / (1024.0 * 1024.0));
    } else {
        snprintf(buf, buf_size, "%.2f Go", size / (1024.0 * 1024.0 * 1024.0));
    }
}

/* Fonction utilitaire pour recharger la liste et mettre a jour le chemin */
static void refresh_directory(FileList *list, char *cwd, size_t cwd_size, int *selected_index)
{
    fs_filelist_free(list);
    *list = fs_scan_list_current();
    *selected_index = -1;
    if (platform_getcwd(cwd, cwd_size) != 0) {
        snprintf(cwd, cwd_size, ".");
    }
}

/* Helper pour afficher un bouton icone avec info-bulle (desactivee si une popup est ouverte) */
static int icon_button(struct nk_context *ctx, const struct nk_style_button *style,
                       SDL_Texture *icon, const char *fallback_label, const char *tooltip,
                       int allow_tooltip)
{
    if (allow_tooltip && nk_widget_is_hovered(ctx) && tooltip) {
        nk_tooltip(ctx, tooltip);
    }
    if (icon) {
        return nk_button_image_styled(ctx, style, nk_image_ptr(icon));
    }
    return nk_button_label_styled(ctx, style, fallback_label);
}

void cli_run(void)
{
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return;
    }

    SDL_Window *window;
    SDL_Renderer *renderer;
    if (!SDL_CreateWindowAndRenderer("FileManager", WIN_W, WIN_H, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        fprintf(stderr, "Fenetre: %s\n", SDL_GetError());
        SDL_Quit();
        return;
    }

    /* Chargement des icones PNG au demarrage (avant tout changement de dossier) */
    SDL_Texture *icons[ICON_COUNT] = {
        load_icon_png(renderer, "assets/parent.png"),
        load_icon_png(renderer, "assets/refresh.png"),
        load_icon_png(renderer, "assets/new_dir.png"),
        load_icon_png(renderer, "assets/new_file.png"),
        load_icon_png(renderer, "assets/copy.png"),
        load_icon_png(renderer, "assets/cut.png"),
        load_icon_png(renderer, "assets/paste.png"),
        load_icon_png(renderer, "assets/rename.png"),
        load_icon_png(renderer, "assets/delete.png"),
        load_icon_png(renderer, "assets/classify.png")
    };

    SDL_StartTextInput(window);

    struct nk_user_font font;
    font.userdata = nk_handle_ptr(NULL);
    font.height   = CHAR_SIZE;
    font.width    = text_width;

    struct nk_context ctx;
    nk_init_default(&ctx, &font);
    ctx.style.button.text_alignment = NK_TEXT_LEFT;
    apply_theme(&ctx);

    /* Etat initial */
    FileList list = { .items = NULL, .count = 0, .capacity = 0 };
    char current_path[PLATFORM_PATH_MAX];
    char status_msg[256] = "Simple clic: selectionner | Double clic: ouvrir";
    int selected_index = -1;

    /* Variables pour le double clic */
    int last_clicked_index = -1;
    Uint64 last_click_time = 0;

    /* Variables pour Copier / Couper / Coller et Popups */
    Clipboard clip = { 0 };
    PopupType active_popup = POPUP_NONE;
    char input_buf[256] = { 0 };
    int input_len = 0;

    /* Variables pour la Recherche (search.h) */
    char search_buf[128] = { 0 };
    int search_len = 0;
    int search_crit_idx = 0; /* 0: Nom, 1: Extension, 2: Taille, 3: Date */
    const Criterion criteria_map[4] = { BY_NAME, BY_EXT, BY_SIZE, BY_DATE };
    const char *criteria_labels[4] = { "Nom", "Ext", "Taille", "Date" };

    /* Variables pour le Rangement / Regles personnalisees (rules.h + classify.h) */
    int rule_crit_idx = 0;
    char rule_pattern_buf[64] = { 0 };
    int rule_pattern_len = 0;
    char rule_dest_buf[128] = { 0 };
    int rule_dest_len = 0;
    char drives_list[16][PLATFORM_PATH_MAX];
    int drives_count = 0;


    refresh_directory(&list, current_path, sizeof(current_path), &selected_index);

    /* Styles de boutons personnalises */
    struct nk_style_button style_dir = ctx.style.button;
    style_dir.normal      = nk_style_item_color(nk_rgb(38, 44, 58));
    style_dir.hover       = nk_style_item_color(nk_rgb(52, 62, 82));
    style_dir.text_normal = nk_rgb(255, 205, 80); /* Jaune dore pour les dossiers */
    style_dir.text_hover  = nk_rgb(255, 225, 130);
    style_dir.rounding    = 2.0f;

    struct nk_style_button style_file = ctx.style.button;
    style_file.normal      = nk_style_item_color(nk_rgb(30, 34, 44));
    style_file.hover       = nk_style_item_color(nk_rgb(45, 52, 66));
    style_file.text_normal = nk_rgb(200, 215, 230); /* Bleu-gris clair pour les fichiers */
    style_file.rounding    = 2.0f;

    struct nk_style_button style_selected = ctx.style.button;
    style_selected.normal      = nk_style_item_color(nk_rgb(37, 99, 235)); /* Bleu vif */
    style_selected.hover       = nk_style_item_color(nk_rgb(59, 130, 246));
    style_selected.text_normal = nk_rgb(255, 255, 255);
    style_selected.rounding    = 2.0f;

    struct nk_style_button style_header = ctx.style.button;
    style_header.normal      = nk_style_item_color(nk_rgb(32, 38, 50));
    style_header.hover       = nk_style_item_color(nk_rgb(32, 38, 50));
    style_header.active      = nk_style_item_color(nk_rgb(32, 38, 50));
    style_header.text_normal = nk_rgb(150, 165, 185);
    style_header.text_hover  = nk_rgb(150, 165, 185);
    style_header.rounding    = 2.0f;

    struct nk_style_button style_btn_green = ctx.style.button;
    style_btn_green.text_alignment = NK_TEXT_CENTERED;
    style_btn_green.padding        = nk_vec2(4.0f, 4.0f);
    style_btn_green.normal         = nk_style_item_color(nk_rgb(22, 115, 70));
    style_btn_green.hover          = nk_style_item_color(nk_rgb(30, 145, 90));

    struct nk_style_button style_btn_red = ctx.style.button;
    style_btn_red.text_alignment = NK_TEXT_CENTERED;
    style_btn_red.padding        = nk_vec2(4.0f, 4.0f);
    style_btn_red.normal         = nk_style_item_color(nk_rgb(155, 38, 48));
    style_btn_red.hover          = nk_style_item_color(nk_rgb(185, 48, 60));

    struct nk_style_button style_btn_purple = ctx.style.button;
    style_btn_purple.text_alignment = NK_TEXT_CENTERED;
    style_btn_purple.padding        = nk_vec2(4.0f, 4.0f);
    style_btn_purple.normal         = nk_style_item_color(nk_rgb(109, 40, 217));
    style_btn_purple.hover          = nk_style_item_color(nk_rgb(124, 58, 237));

    struct nk_style_button style_toolbar = ctx.style.button;
    style_toolbar.text_alignment = NK_TEXT_CENTERED;
    style_toolbar.padding        = nk_vec2(4.0f, 4.0f);

    int running = 1;
    while (running) {
        /* 1. Entrees */
        SDL_Event e;
        nk_input_begin(&ctx);
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
            case SDL_EVENT_QUIT:
                running = 0;
                break;
            case SDL_EVENT_MOUSE_MOTION:
                nk_input_motion(&ctx, (int)e.motion.x, (int)e.motion.y);
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
                if (e.button.button == SDL_BUTTON_LEFT)
                    nk_input_button(&ctx, NK_BUTTON_LEFT,
                                    (int)e.button.x, (int)e.button.y,
                                    e.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
                break;
            case SDL_EVENT_MOUSE_WHEEL:
                nk_input_scroll(&ctx, nk_vec2(e.wheel.x, e.wheel.y));
                break;
            case SDL_EVENT_TEXT_INPUT:
                for (int i = 0; e.text.text[i] != '\0'; i++) {
                    unsigned char ch = (unsigned char)e.text.text[i];
                    if (ch >= 32 && ch < 127) {
                        nk_input_char(&ctx, (char)ch);
                    }
                }
                break;
            case SDL_EVENT_KEY_DOWN:
                if (e.key.key == SDLK_BACKSPACE)
                    nk_input_key(&ctx, NK_KEY_BACKSPACE, 1);
                else if (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER)
                    nk_input_key(&ctx, NK_KEY_ENTER, 1);
                else if (e.key.key == SDLK_LEFT)
                    nk_input_key(&ctx, NK_KEY_LEFT, 1);
                else if (e.key.key == SDLK_RIGHT)
                    nk_input_key(&ctx, NK_KEY_RIGHT, 1);
                break;
            case SDL_EVENT_KEY_UP:
                if (e.key.key == SDLK_BACKSPACE)
                    nk_input_key(&ctx, NK_KEY_BACKSPACE, 0);
                else if (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER)
                    nk_input_key(&ctx, NK_KEY_ENTER, 0);
                else if (e.key.key == SDLK_LEFT)
                    nk_input_key(&ctx, NK_KEY_LEFT, 0);
                else if (e.key.key == SDLK_RIGHT)
                    nk_input_key(&ctx, NK_KEY_RIGHT, 0);
                break;
            }
        }
        nk_input_end(&ctx);

        int win_w = WIN_W, win_h = WIN_H;
        SDL_GetWindowSize(window, &win_w, &win_h);

        /* 2. Interface */
        if (nk_begin(&ctx, "Explorateur", nk_rect(0, 0, (float)win_w, (float)win_h),
                     NK_WINDOW_BORDER | NK_WINDOW_TITLE)) {
            
            int allow_tooltip = (active_popup == POPUP_NONE);

            /* Barre d'adresse + bouton Disques */
            float path_w = (float)(win_w - 115);
            if (path_w < 100.0f) path_w = 100.0f;

            nk_layout_row_begin(&ctx, NK_STATIC, 24, 2);
            nk_layout_row_push(&ctx, 80);
            if (allow_tooltip && nk_widget_is_hovered(&ctx)) {
                nk_tooltip(&ctx, "Changer de disque ou partition");
            }
            if (nk_button_label_styled(&ctx, &style_toolbar, "Disques")) {
                drives_count = platform_list_drives(drives_list, 16);
                active_popup = POPUP_DRIVES;
            }
            nk_layout_row_push(&ctx, path_w);
            nk_labelf(&ctx, NK_TEXT_LEFT, "Chemin : %s", current_path);
            nk_layout_row_end(&ctx);

            /* Calcul de la liste affichee (filtree si une recherche est saisie, sinon complete) */
            FileList filtered_list = { .items = NULL, .count = 0, .capacity = 0 };
            const FileList *view_list = &list;
            int is_searching = (search_len > 0);

            if (is_searching) {
                filtered_list = search_by_criterion(&list, criteria_map[search_crit_idx], search_buf);
                view_list = &filtered_list;
            }

            int has_selection = (selected_index >= 0 && (size_t)selected_index < view_list->count &&
                                 strcmp(view_list->items[selected_index].name, "..") != 0);

            float gap_w = 35.0f; /* Espace de separation entre Tri et la recherche */
            float search_box_w = (float)(win_w - 500) - gap_w;
            if (search_box_w < 120.0f) search_box_w = 120.0f;

            nk_layout_row_begin(&ctx, NK_STATIC, 32, 14);

            nk_layout_row_push(&ctx, 32);
            if (icon_button(&ctx, &style_toolbar, icons[ICON_PARENT], "..", "Dossier parent", allow_tooltip)) {
                fo_change_dir("..");
                search_buf[0] = '\0';
                search_len = 0;
                refresh_directory(&list, current_path, sizeof(current_path), &selected_index);
                last_clicked_index = -1;
                snprintf(status_msg, sizeof(status_msg), "Dossier parent ouvert.");
            }

            nk_layout_row_push(&ctx, 32);
            if (icon_button(&ctx, &style_toolbar, icons[ICON_REFRESH], "Act", "Actualiser", allow_tooltip)) {
                refresh_directory(&list, current_path, sizeof(current_path), &selected_index);
                last_clicked_index = -1;
                snprintf(status_msg, sizeof(status_msg), "Liste actualisee.");
            }

            nk_layout_row_push(&ctx, 32);
            if (icon_button(&ctx, &style_btn_green, icons[ICON_NEW_DIR], "+D", "Nouveau dossier", allow_tooltip)) {
                active_popup = POPUP_NEW_DIR;
                input_buf[0] = '\0';
                input_len = 0;
            }

            nk_layout_row_push(&ctx, 32);
            if (icon_button(&ctx, &style_btn_green, icons[ICON_NEW_FILE], "+F", "Nouveau fichier", allow_tooltip)) {
                active_popup = POPUP_NEW_FILE;
                input_buf[0] = '\0';
                input_len = 0;
            }

            nk_layout_row_push(&ctx, 32);
            if (icon_button(&ctx, &style_toolbar, icons[ICON_COPY], "Cp", "Copier", allow_tooltip)) {
                if (has_selection) {
                    const FileInfo *sel = &view_list->items[selected_index];
                    clip.active = 1;
                    clip.is_cut = 0;
                    clip.is_dir = sel->is_dir;
                    snprintf(clip.name, sizeof(clip.name), "%s", sel->name);
                    snprintf(clip.src_path, sizeof(clip.src_path), "%s/%s", current_path, sel->name);
                    snprintf(status_msg, sizeof(status_msg), "Copie : %s", sel->name);
                } else {
                    snprintf(status_msg, sizeof(status_msg), "Selectionnez un element d'abord.");
                }
            }

            nk_layout_row_push(&ctx, 32);
            if (icon_button(&ctx, &style_toolbar, icons[ICON_CUT], "Ct", "Couper", allow_tooltip)) {
                if (has_selection) {
                    const FileInfo *sel = &view_list->items[selected_index];
                    clip.active = 1;
                    clip.is_cut = 1;
                    clip.is_dir = sel->is_dir;
                    snprintf(clip.name, sizeof(clip.name), "%s", sel->name);
                    snprintf(clip.src_path, sizeof(clip.src_path), "%s/%s", current_path, sel->name);
                    snprintf(status_msg, sizeof(status_msg), "Coupe : %s", sel->name);
                } else {
                    snprintf(status_msg, sizeof(status_msg), "Selectionnez un element d'abord.");
                }
            }

            nk_layout_row_push(&ctx, 32);
            if (icon_button(&ctx, &style_toolbar, icons[ICON_PASTE], "Cl", "Coller", allow_tooltip)) {
                if (clip.active) {
                    char dst_path[PLATFORM_PATH_MAX];
                    snprintf(dst_path, sizeof(dst_path), "%s/%s", current_path, clip.name);

                    if (clip.is_cut) {
                        if (strcmp(clip.src_path, dst_path) == 0) {
                            snprintf(status_msg, sizeof(status_msg), "L'element est deja dans ce dossier.");
                        } else {
                            fo_rename(clip.src_path, dst_path);
                            clip.active = 0;
                            refresh_directory(&list, current_path, sizeof(current_path), &selected_index);
                            last_clicked_index = -1;
                            snprintf(status_msg, sizeof(status_msg), "Deplace : %s", clip.name);
                        }
                    } else {
                        if (strcmp(clip.src_path, dst_path) == 0) {
                            snprintf(dst_path, sizeof(dst_path), "%s/copie_%s", current_path, clip.name);
                        }

                        int res = clip.is_dir ? fo_copy_dir(clip.src_path, dst_path)
                                              : fo_copy_file(clip.src_path, dst_path);
                        if (res == 0) {
                            refresh_directory(&list, current_path, sizeof(current_path), &selected_index);
                            last_clicked_index = -1;
                            snprintf(status_msg, sizeof(status_msg), "Colle : %s", clip.name);
                        } else {
                            snprintf(status_msg, sizeof(status_msg), "Erreur lors du collage.");
                        }
                    }
                } else {
                    snprintf(status_msg, sizeof(status_msg), "Presse-papier vide.");
                }
            }

            nk_layout_row_push(&ctx, 32);
            if (icon_button(&ctx, &style_toolbar, icons[ICON_RENAME], "Ren", "Renommer", allow_tooltip)) {
                if (has_selection) {
                    active_popup = POPUP_RENAME;
                    snprintf(input_buf, sizeof(input_buf), "%s", view_list->items[selected_index].name);
                    input_len = (int)strlen(input_buf);
                } else {
                    snprintf(status_msg, sizeof(status_msg), "Selectionnez un element a renommer.");
                }
            }

            nk_layout_row_push(&ctx, 32);
            if (icon_button(&ctx, &style_btn_red, icons[ICON_DELETE], "Sup", "Supprimer", allow_tooltip)) {
                if (has_selection) {
                    active_popup = POPUP_DELETE;
                } else {
                    snprintf(status_msg, sizeof(status_msg), "Selectionnez un element a supprimer.");
                }
            }

            nk_layout_row_push(&ctx, 32);
            if (icon_button(&ctx, &style_btn_purple, icons[ICON_CLASSIFY], "Tri", "Classer / Ranger les fichiers", allow_tooltip)) {
                active_popup = POPUP_CLASSIFY;
                rule_pattern_buf[0] = '\0';
                rule_pattern_len = 0;
                rule_dest_buf[0] = '\0';
                rule_dest_len = 0;
            }

            /* Espace vide entre l'icone Tri et la barre de recherche */
            nk_layout_row_push(&ctx, gap_w);
            nk_spacing(&ctx, 1);

            /* Bouton de choix du critere de recherche (Nom -> Ext -> Taille -> Date) */
            nk_layout_row_push(&ctx, 60);
            if (allow_tooltip && nk_widget_is_hovered(&ctx)) {
                nk_tooltip(&ctx, "Critere de recherche (cliquer pour changer)");
            }
            if (nk_button_label_styled(&ctx, &style_toolbar, criteria_labels[search_crit_idx])) {
                search_crit_idx = (search_crit_idx + 1) % 4;
                selected_index = -1;
            }

            /* Champ de recherche en temps reel */
            nk_layout_row_push(&ctx, search_box_w);
            int prev_search_len = search_len;
            nk_edit_string(&ctx, NK_EDIT_SIMPLE, search_buf, &search_len, sizeof(search_buf) - 1, nk_filter_default);
            search_buf[search_len] = '\0';
            if (search_len != prev_search_len) {
                selected_index = -1;
                last_clicked_index = -1;
            }

            /* Bouton X pour effacer la recherche */
            nk_layout_row_push(&ctx, 26);
            if (nk_button_label_styled(&ctx, &style_toolbar, "X")) {
                search_buf[0] = '\0';
                search_len = 0;
                selected_index = -1;
                last_clicked_index = -1;
            }

            nk_layout_row_end(&ctx);

            /* Re-evaluer view_list si search_buf vient d'etre modifie sur cette frame */
            if (is_searching) {
                fs_filelist_free(&filtered_list);
            }
            is_searching = (search_len > 0);
            if (is_searching) {
                filtered_list = search_by_criterion(&list, criteria_map[search_crit_idx], search_buf);
                view_list = &filtered_list;
            } else {
                view_list = &list;
            }
            has_selection = (selected_index >= 0 && (size_t)selected_index < view_list->count &&
                             strcmp(view_list->items[selected_index].name, "..") != 0);

            /* Calcul des largeurs de colonnes pour la liste (Type | Nom | Taille | Date modif.) */
            float list_area_w = (float)(win_w - 44);
            float col_type_w  = 64.0f;
            float col_size_w  = 110.0f;
            float col_date_w  = 155.0f;
            float col_name_w  = list_area_w - (col_type_w + col_size_w + col_date_w + 18.0f);
            if (col_name_w < 140.0f) col_name_w = 140.0f;

            /* En-tete des colonnes */
            nk_layout_row_begin(&ctx, NK_STATIC, 24, 4);
            nk_layout_row_push(&ctx, col_type_w);
            nk_button_label_styled(&ctx, &style_header, "Type");
            nk_layout_row_push(&ctx, col_name_w);
            nk_button_label_styled(&ctx, &style_header, "Nom");
            nk_layout_row_push(&ctx, col_size_w);
            nk_button_label_styled(&ctx, &style_header, "Taille");
            nk_layout_row_push(&ctx, col_date_w);
            nk_button_label_styled(&ctx, &style_header, "Date modif.");
            nk_layout_row_end(&ctx);

            /* Zone defilante pour la liste */
            nk_layout_row_dynamic(&ctx, (float)(win_h - 170), 1);
            if (nk_group_begin(&ctx, "ListeFichiers", NK_WINDOW_BORDER)) {
                for (size_t i = 0; i < view_list->count; i++) {
                    const FileInfo *item = &view_list->items[i];

                    if (strcmp(item->name, ".") == 0 || strcmp(item->name, "..") == 0) continue;

                    char size_str[32];
                    char date_str[32];
                    if (item->is_dir) {
                        snprintf(size_str, sizeof(size_str), "-");
                    } else {
                        format_size(item->size, size_str, sizeof(size_str));
                    }
                    format_mtime(item->mtime, date_str, sizeof(date_str));

                    const struct nk_style_button *btn_style = &style_file;
                    if ((int)i == selected_index) {
                        btn_style = &style_selected;
                    } else if (item->is_dir) {
                        btn_style = &style_dir;
                    }

                    int row_clicked = 0;
                    nk_layout_row_begin(&ctx, NK_STATIC, 26, 4);

                    nk_layout_row_push(&ctx, col_type_w);
                    if (nk_button_label_styled(&ctx, btn_style, item->is_dir ? "[DIR]" : "FILE")) {
                        row_clicked = 1;
                    }

                    nk_layout_row_push(&ctx, col_name_w);
                    if (nk_button_label_styled(&ctx, btn_style, item->name)) {
                        row_clicked = 1;
                    }

                    nk_layout_row_push(&ctx, col_size_w);
                    if (nk_button_label_styled(&ctx, btn_style, size_str)) {
                        row_clicked = 1;
                    }

                    nk_layout_row_push(&ctx, col_date_w);
                    if (nk_button_label_styled(&ctx, btn_style, date_str)) {
                        row_clicked = 1;
                    }

                    nk_layout_row_end(&ctx);

                    if (row_clicked && active_popup == POPUP_NONE) {
                        Uint64 now = SDL_GetTicks();

                        if ((int)i == last_clicked_index && (now - last_click_time) <= DOUBLE_CLICK_MS) {
                            last_clicked_index = -1;
                            if (item->is_dir) {
                                fo_change_dir(item->name);
                                search_buf[0] = '\0';
                                search_len = 0;
                                refresh_directory(&list, current_path, sizeof(current_path), &selected_index);
                                snprintf(status_msg, sizeof(status_msg), "Dossier ouvert.");
                                break;
                            }
                            else
                            {
                                fo_open_file(item->path);
                                snprintf(status_msg, sizeof(status_msg), "Ouverture de : %s", item->name);
                            }
                        } else {
                            selected_index = (int)i;
                            last_clicked_index = (int)i;
                            last_click_time = now;
                            snprintf(status_msg, sizeof(status_msg), "Selection : %s", item->name);
                        }
                    }
                }
                nk_group_end(&ctx);
            }

            /* Barre d'etat en bas */
            nk_layout_row_dynamic(&ctx, 22, 1);
            if (is_searching) {
                nk_labelf(&ctx, NK_TEXT_LEFT, "Recherche (%s = '%s') : %zu resultat(s)",
                          criteria_labels[search_crit_idx], search_buf, view_list->count);
            } else if (clip.active) {
                nk_labelf(&ctx, NK_TEXT_LEFT, "%s  |  %s : %s",
                          status_msg, clip.is_cut ? "Coupe" : "Copie", clip.name);
            } else {
                nk_labelf(&ctx, NK_TEXT_LEFT, "%s", status_msg);
            }

            /* ---------- Popups modales (Creation / Renommage / Suppression / Classement) ---------- */
            if (active_popup != POPUP_NONE) {
                float pop_w = (active_popup == POPUP_CLASSIFY || active_popup == POPUP_DRIVES) ? 460.0f : 400.0f;
                float pop_h = (active_popup == POPUP_CLASSIFY) ? 270.0f : (active_popup == POPUP_DRIVES)   ? 260.0f : 150.0f;
                struct nk_rect popup_bounds = nk_rect((win_w - pop_w) / 2.0f, (win_h - pop_h) / 2.0f, pop_w, pop_h);

                const char *title = "Action";
                if (active_popup == POPUP_NEW_DIR)  title = "Nouveau dossier";
                if (active_popup == POPUP_NEW_FILE) title = "Nouveau fichier";
                if (active_popup == POPUP_RENAME)   title = "Renommer";
                if (active_popup == POPUP_DELETE)   title = "Confirmer la suppression";
                if (active_popup == POPUP_CLASSIFY) title = "Ranger / Classifier les fichiers";
                if (active_popup == POPUP_DRIVES)   title = "Disques et partitions";

                if (nk_popup_begin(&ctx, NK_POPUP_STATIC, title, NK_WINDOW_BORDER | NK_WINDOW_TITLE, popup_bounds)) {
                    if (active_popup == POPUP_DELETE) {
                        nk_layout_row_dynamic(&ctx, 28, 1);
                        if (has_selection) {
                            nk_labelf(&ctx, NK_TEXT_LEFT, "Supprimer '%s' ?", view_list->items[selected_index].name);
                        }

                        nk_layout_row_dynamic(&ctx, 30, 2);
                        if (nk_button_label_styled(&ctx, &style_btn_red, "Oui, supprimer")) {
                            if (has_selection) {
                                fo_delete(view_list->items[selected_index].name);
                                refresh_directory(&list, current_path, sizeof(current_path), &selected_index);
                                last_clicked_index = -1;
                                snprintf(status_msg, sizeof(status_msg), "Element supprime.");
                            }
                            active_popup = POPUP_NONE;
                            nk_popup_close(&ctx);
                        }
                        if (nk_button_label_styled(&ctx, &style_toolbar, "Annuler")) {
                            active_popup = POPUP_NONE;
                            nk_popup_close(&ctx);
                        }
                    } else if (active_popup == POPUP_CLASSIFY) {
                        nk_layout_row_dynamic(&ctx, 22, 1);
                        nk_label(&ctx, "1. Rangement auto (Images, Documents, Code, Archives) :", NK_TEXT_LEFT);

                        nk_layout_row_dynamic(&ctx, 30, 1);
                        if (nk_button_label_styled(&ctx, &style_btn_purple, "Lancer le rangement par defaut")) {
                            int moved = classify_auto_defaults(&list);
                            refresh_directory(&list, current_path, sizeof(current_path), &selected_index);
                            last_clicked_index = -1;
                            snprintf(status_msg, sizeof(status_msg), "%d fichier(s) classe(s) automatiquement.", moved);
                            active_popup = POPUP_NONE;
                            nk_popup_close(&ctx);
                        }

                        nk_layout_row_dynamic(&ctx, 24, 1);
                        nk_label(&ctx, "2. Ou appliquer une regle personnalisee :", NK_TEXT_LEFT);

                        nk_layout_row_begin(&ctx, NK_STATIC, 28, 2);
                        nk_layout_row_push(&ctx, 110);
                        if (nk_button_label_styled(&ctx, &style_toolbar, criteria_labels[rule_crit_idx])) {
                            rule_crit_idx = (rule_crit_idx + 1) % 4;
                        }
                        nk_layout_row_push(&ctx, pop_w - 140);
                        nk_edit_string(&ctx, NK_EDIT_SIMPLE, rule_pattern_buf, &rule_pattern_len,
                                       sizeof(rule_pattern_buf) - 1, nk_filter_default);
                        rule_pattern_buf[rule_pattern_len] = '\0';
                        nk_layout_row_end(&ctx);

                        nk_layout_row_begin(&ctx, NK_STATIC, 28, 2);
                        nk_layout_row_push(&ctx, 110);
                        nk_label(&ctx, "Dossier cible :", NK_TEXT_LEFT);
                        nk_layout_row_push(&ctx, pop_w - 140);
                        nk_edit_string(&ctx, NK_EDIT_SIMPLE, rule_dest_buf, &rule_dest_len,
                                       sizeof(rule_dest_buf) - 1, nk_filter_default);
                        rule_dest_buf[rule_dest_len] = '\0';
                        nk_layout_row_end(&ctx);

                        nk_layout_row_dynamic(&ctx, 30, 2);
                        if (nk_button_label_styled(&ctx, &style_btn_green, "Appliquer la regle")) {
                            if (rule_pattern_len > 0 && rule_dest_len > 0) {
                                RuleSet custom;
                                ruleset_init(&custom);
                                ruleset_add(&custom, criteria_map[rule_crit_idx], rule_pattern_buf, rule_dest_buf);
                                int moved = classify_apply_ruleset(&list, &custom);
                                ruleset_free(&custom);

                                refresh_directory(&list, current_path, sizeof(current_path), &selected_index);
                                last_clicked_index = -1;
                                snprintf(status_msg, sizeof(status_msg), "%d fichier(s) deplace(s) vers '%s'.",
                                         moved, rule_dest_buf);
                            }
                            active_popup = POPUP_NONE;
                            nk_popup_close(&ctx);
                        }
                        if (nk_button_label_styled(&ctx, &style_toolbar, "Fermer")) {
                            active_popup = POPUP_NONE;
                            nk_popup_close(&ctx);
                        }
                    } else if (active_popup == POPUP_DRIVES) {
                        int close_popup = 0;

                        nk_layout_row_dynamic(&ctx, 22, 1);
                        nk_label(&ctx, "Selectionnez un lecteur ou point de montage :", NK_TEXT_LEFT);

                        nk_layout_row_dynamic(&ctx, 150, 1);
                        if (nk_group_begin(&ctx, "ListeDisques", NK_WINDOW_BORDER)) {
                            nk_layout_row_dynamic(&ctx, 28, 1);
                            for (int d = 0; d < drives_count; d++) {
                                if (nk_button_label_styled(&ctx, &style_dir, drives_list[d])) {
                                    fo_change_dir(drives_list[d]);
                                    search_buf[0] = '\0';
                                    search_len = 0;
                                    refresh_directory(&list, current_path, sizeof(current_path), &selected_index);
                                    last_clicked_index = -1;
                                    snprintf(status_msg, sizeof(status_msg), "Disque ouvert : %s", drives_list[d]);
                                    close_popup = 1;
                                    break;
                                }
                            }
                            nk_group_end(&ctx);
                        }

                        nk_layout_row_dynamic(&ctx, 30, 1);
                        if (nk_button_label_styled(&ctx, &style_toolbar, "Fermer")) {
                            close_popup = 1;
                        }

                        if (close_popup) {
                            active_popup = POPUP_NONE;
                            nk_popup_close(&ctx);
                        }
                    } else {
                        nk_layout_row_dynamic(&ctx, 22, 1);
                        nk_label(&ctx, "Nom :", NK_TEXT_LEFT);

                        nk_layout_row_dynamic(&ctx, 30, 1);
                        nk_edit_string(&ctx, NK_EDIT_SIMPLE, input_buf, &input_len, sizeof(input_buf) - 1, nk_filter_default);
                        input_buf[input_len] = '\0';

                        nk_layout_row_dynamic(&ctx, 30, 2);
                        if (nk_button_label_styled(&ctx, &style_btn_green, "Valider")) {
                            if (input_len > 0) {
                                if (active_popup == POPUP_NEW_DIR) {
                                    fo_create_dir(input_buf);
                                    snprintf(status_msg, sizeof(status_msg), "Dossier '%s' cree.", input_buf);
                                } else if (active_popup == POPUP_NEW_FILE) {
                                    fo_create_file(input_buf);
                                    snprintf(status_msg, sizeof(status_msg), "Fichier '%s' cree.", input_buf);
                                } else if (active_popup == POPUP_RENAME && has_selection) {
                                    fo_rename(view_list->items[selected_index].name, input_buf);
                                    snprintf(status_msg, sizeof(status_msg), "Renomme en '%s'.", input_buf);
                                }
                                refresh_directory(&list, current_path, sizeof(current_path), &selected_index);
                                last_clicked_index = -1;
                            }
                            active_popup = POPUP_NONE;
                            nk_popup_close(&ctx);
                        }
                        if (nk_button_label_styled(&ctx, &style_toolbar, "Annuler")) {
                            active_popup = POPUP_NONE;
                            nk_popup_close(&ctx);
                        }
                    }
                    nk_popup_end(&ctx);
                } else {
                    active_popup = POPUP_NONE;
                }
            }

            if (is_searching) {
                fs_filelist_free(&filtered_list);
            }
        }
        nk_end(&ctx);

        /* 3. Rendu */
        render(renderer, &ctx);
        nk_clear(&ctx);
    }

    /* Liberation des textures PNG */
    for (int i = 0; i < ICON_COUNT; i++) {
        if (icons[i]) {
            SDL_DestroyTexture(icons[i]);
        }
    }

    SDL_StopTextInput(window);
    fs_filelist_free(&list);
    nk_free(&ctx);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
