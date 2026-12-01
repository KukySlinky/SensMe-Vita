#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <vita2d.h>
#include <psp2/ctrl.h>
#include <psp2/io/dirent.h>
#include <psp2/kernel/processmgr.h>

#define SCREEN_W 960
#define SCREEN_H 544
#define HOLD_DELETE_TIME 3.0f
#define MAX_ITEMS 64

typedef enum {
    CAT_FAVORITES = 0,
    CAT_RECENT,
    CAT_GAMES,
    CAT_PSP_PS1,
    CAT_PORTS,
    CAT_HOMEBREW,
    CAT_EXTRA,
    CAT_COUNT
} CategoryID;

typedef struct {
    char title_id[16];
    char name[128];
    CategoryID category;
    int is_favorite;
    vita2d_texture *cover_tex;
} Item;

static Item g_items[MAX_ITEMS];
static int g_item_count = 0;

static int active_category_idx = CAT_GAMES;
static int selected_item_idx = 0;
static float current_scroll_pos = 0.0f;

static float dpad_down_hold_timer = 0.0f;
static uint64_t last_tick_time = 0;

// Texturas por defecto y marcos
static vita2d_texture *placeholder_tex = NULL;

// Escanear ux0:app/ para detectar TITLEIDs e icon0.png
void scan_ux0_apps() {
    SceUID dfd = sceIoDopen("ux0:app");
    if (dfd < 0) return;

    SceIoDirent dir;
    memset(&dir, 0, sizeof(SceIoDirent));

    g_item_count = 0;

    while (sceIoDread(dfd, &dir) > 0 && g_item_count < MAX_ITEMS) {
        if (SCE_S_ISDIR(dir.d_stat.st_mode)) {
            if (strcmp(dir.d_name, ".") == 0 || strcmp(dir.d_name, "..") == 0) continue;

            Item *item = &g_items[g_item_count];
            snprintf(item->title_id, sizeof(item->title_id), "%s", dir.d_name);
            snprintf(item->name, sizeof(item->name), "%s", dir.d_name);
            item->category = CAT_GAMES;
            item->is_favorite = 0;
            item->cover_tex = NULL;

            // Ruta de prueba a icon0.png del juego
            char icon_path[128];
            snprintf(icon_path, sizeof(icon_path), "ux0:app/%s/sce_sys/icon0.png", dir.d_name);

            vita2d_texture *tex = vita2d_load_PNG_file(icon_path);
            if (tex) {
                item->cover_tex = tex;
            } else {
                item->cover_tex = placeholder_tex;
            }

            g_item_count++;
        }
    }
    sceIoDclose(dfd);
}

// Utilidad para color de barra (Verde -> Rojo)
unsigned int get_hold_bar_color(float progress) {
    if (progress < 0.0f) progress = 0.0f;
    if (progress > 1.0f) progress = 1.0f;

    unsigned char r = (unsigned char)(progress * 255.0f);
    unsigned char g = (unsigned char)((1.0f - progress) * 255.0f);
    unsigned char b = 0;
    unsigned char a = 230;

    return RGBA8(r, g, b, a);
}

// Dibujar barra minimalista redondeada
void draw_delete_progress_bar(float progress) {
    if (progress <= 0.0f) return;

    float bar_x = 30.0f;
    float bar_y = 490.0f;
    float bar_w = 180.0f;
    float bar_h = 10.0f;
    float radius = bar_h / 2.0f;

    vita2d_draw_fill_circle(bar_x + radius, bar_y + radius, radius, RGBA8(40, 40, 50, 180));
    vita2d_draw_fill_circle(bar_x + bar_w - radius, bar_y + radius, radius, RGBA8(40, 40, 50, 180));
    vita2d_draw_rectangle(bar_x + radius, bar_y, bar_w - (radius * 2.0f), bar_h, RGBA8(40, 40, 50, 180));

    float fill_w = bar_w * progress;
    if (fill_w > (radius * 2.0f)) {
        unsigned int color = get_hold_bar_color(progress);
        vita2d_draw_fill_circle(bar_x + radius, bar_y + radius, radius, color);
        vita2d_draw_fill_circle(bar_x + fill_w - radius, bar_y + radius, radius, color);
        vita2d_draw_rectangle(bar_x + radius, bar_y, fill_w - (radius * 2.0f), bar_h, color);
    }
}

int main(int argc, char *argv[]) {
    vita2d_init();
    vita2d_set_clear_color(RGBA8(12, 14, 20, 255));

    SceCtrlData pad, last_pad;
    memset(&pad, 0, sizeof(SceCtrlData));
    memset(&last_pad, 0, sizeof(SceCtrlData));
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_DIGITAL);

    // Crear textura placeholder en blanco por si no encuentra icon0.png
    placeholder_tex = vita2d_create_empty_texture(128, 128);

    // Escanear juegos instalados en ux0:app/
    scan_ux0_apps();

    while (1) {
        sceCtrlPeekBufferPositive(0, &pad, 1);

        if ((pad.buttons & SCE_CTRL_START) && (pad.buttons & SCE_CTRL_SELECT)) {
            break;
        }

        uint64_t current_time = sceKernelGetSystemTimeWide();
        float dt = (last_tick_time == 0) ? 0.016f : (float)(current_time - last_tick_time) / 1000000.0f;
        last_tick_time = current_time;

        // Navegación izquierda / derecha en el carrusel
        if ((pad.buttons & SCE_CTRL_RIGHT) && !(last_pad.buttons & SCE_CTRL_RIGHT)) {
            if (selected_item_idx < g_item_count - 1) selected_item_idx++;
        }
        if ((pad.buttons & SCE_CTRL_LEFT) && !(last_pad.buttons & SCE_CTRL_LEFT)) {
            if (selected_item_idx > 0) selected_item_idx--;
        }

        // Cruceta Arriba: Marcar favorito
        if ((pad.buttons & SCE_CTRL_UP) && !(last_pad.buttons & SCE_CTRL_UP)) {
            if (g_item_count > 0 && active_category_idx != CAT_FAVORITES) {
                g_items[selected_item_idx].is_favorite = 1;
                active_category_idx = CAT_FAVORITES;
            }
        }

        // Cruceta Abajo: Eliminar favorito (3 segundos)
        if (active_category_idx == CAT_FAVORITES) {
            if (pad.buttons & SCE_CTRL_DOWN) {
                dpad_down_hold_timer += dt;
                if (dpad_down_hold_timer >= HOLD_DELETE_TIME) {
                    if (g_item_count > 0) g_items[selected_item_idx].is_favorite = 0;
                    dpad_down_hold_timer = 0.0f;
                    active_category_idx = CAT_GAMES;
                }
            } else {
                dpad_down_hold_timer = 0.0f;
            }
        } else {
            dpad_down_hold_timer = 0.0f;
        }

        last_pad = pad;

        // Interpolación suave del carrusel (lerp)
        current_scroll_pos += ((float)selected_item_idx - current_scroll_pos) * 10.0f * dt;

        // -------------------------------------------------------------
        // RENDERIZADO GRÁFICO
        // -------------------------------------------------------------
        vita2d_start_drawing();
        vita2d_clear_screen();

        // 1. Superficie inferior de reflejos
        vita2d_draw_rectangle(0, 360, SCREEN_W, 184, RGBA8(5, 5, 10, 240));

        // 2. Renderizado del Carrusel de Box + Portadas (icon0.png)
        float center_x = SCREEN_W / 2.0f;
        float center_y = 240.0f; // Elevada para efecto flotante
        float spacing = 160.0f;

        for (int i = 0; i < g_item_count; i++) {
            float offset = (float)i - current_scroll_pos;
            float x = center_x + (offset * spacing) - 64.0f; // Centrar textura de 128px
            float scale = 1.0f - (fabsf(offset) * 0.15f);
            if (scale < 0.6f) scale = 0.6f;

            float y = center_y - (scale * 20.0f); // Elevar la activa central

            if (x > -150.0f && x < SCREEN_W + 150.0f) {
                Item *item = &g_items[i];
                if (item->cover_tex) {
                    // Capa 1: Portada (icon0.png de prueba)
                    vita2d_draw_texture_scale(item->cover_tex, x, y, scale, scale);

                    // Capa 2: Reflejo Invertido Recortado a la mitad con degradado
                    float ref_y = y + (128.0f * scale) + 4.0f;
                    vita2d_draw_texture_scale_tint(
                        item->cover_tex,
                        x, ref_y + (64.0f * scale), // Posición ajustada a la mitad
                        scale, -scale * 0.5f,
