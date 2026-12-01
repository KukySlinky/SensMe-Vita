#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <vita2d.h>
#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>

#define SCREEN_W 960
#define SCREEN_H 544
#define HOLD_DELETE_TIME 3.0f // 3 segundos para eliminar favorito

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
    uint64_t last_played_timestamp;
    vita2d_texture *cover_tex;
} Item;

// Variables de estado del launcher
static int active_category_idx = CAT_GAMES;
static int selected_item_idx = 0;
static float dpad_down_hold_timer = 0.0f;
static uint64_t last_tick_time = 0;

// Utilidad para cambiar de color progresivamente de Verde (0s) a Rojo (3s)
unsigned int get_hold_bar_color(float progress) {
    if (progress < 0.0f) progress = 0.0f;
    if (progress > 1.0f) progress = 1.0f;

    unsigned char r = (unsigned char)(progress * 255.0f);
    unsigned char g = (unsigned char)((1.0f - progress) * 255.0f);
    unsigned char b = 0;
    unsigned char a = 230;

    return RGBA8(r, g, b, a);
}

// Dibujar barra minimalista con bordes redondeados en la esquina inferior izquierda
void draw_delete_progress_bar(float progress) {
    if (progress <= 0.0f) return;

    float bar_x = 30.0f;
    float bar_y = 490.0f;
    float bar_w = 180.0f;
    float bar_h = 10.0f;
    float radius = bar_h / 2.0f;

    // Fondo tenue de la barra (Riel)
    vita2d_draw_fill_circle(bar_x + radius, bar_y + radius, radius, RGBA8(40, 40, 50, 180));
    vita2d_draw_fill_circle(bar_x + bar_w - radius, bar_y + radius, radius, RGBA8(40, 40, 50, 180));
    vita2d_draw_rectangle(bar_x + radius, bar_y, bar_w - (radius * 2.0f), bar_h, RGBA8(40, 40, 50, 180));

    // Relleno activo con cambio de color verde -> rojo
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

    // Bucle principal (60 FPS)
    while (1) {
        sceCtrlPeekBufferPositive(0, &pad, 1);

        // Salir al presionar START + SELECT
        if ((pad.buttons & SCE_CTRL_START) && (pad.buttons & SCE_CTRL_SELECT)) {
            break;
        }

        // Cálculo de delta time para animaciones fluidas y temporizadores
        uint64_t current_time = sceKernelGetSystemTimeWide();
        float dt = (last_tick_time == 0) ? 0.016f : (float)(current_time - last_tick_time) / 1000000.0f;
        last_tick_time = current_time;

        // -------------------------------------------------------------
        // REGLAS DE INTERACCIÓN DE CONTROLES
        // -------------------------------------------------------------

        // 1. Cruceta ARRIBA: Marcar/Mover a Favoritos solo si estás sobre un ítem válido
        if ((pad.buttons & SCE_CTRL_UP) && !(last_pad.buttons & SCE_CTRL_UP)) {
            if (active_category_idx != CAT_FAVORITES) {
                // Aquí cambia el estado en SQLite: item.is_favorite = 1
                active_category_idx = CAT_FAVORITES; // Se activa sección Favoritos arriba
            }
        }

        // 2. Cruceta ABAJO (Sostenida 3 segundos): Eliminar de Favoritos
        if (active_category_idx == CAT_FAVORITES) {
            if (pad.buttons & SCE_CTRL_DOWN) {
                dpad_down_hold_timer += dt;
                if (dpad_down_hold_timer >= HOLD_DELETE_TIME) {
                    // Acción: Quitar de favoritos (is_favorite = 0)
                    dpad_down_hold_timer = 0.0f;
                    active_category_idx = CAT_GAMES; // Regresar a Games si no quedan favoritos
                }
            } else {
                dpad_down_hold_timer = 0.0f; // Cancelar si se suelta antes de 3s
            }
        } else {
            dpad_down_hold_timer = 0.0f;
        }

        last_pad = pad;

        // -------------------------------------------------------------
        // RENDERIZADO GRÁFICO (Capa por Capa)
        // -------------------------------------------------------------
        vita2d_start_drawing();
        vita2d_clear_screen();

        // 1. Base del carrusel y reflejos recortados a la mitad
        vita2d_draw_rectangle(0, 380, SCREEN_W, 164, RGBA8(5, 5, 10, 220));

        // 2. Renderizado de Box (Arte + Frame PNG transparente elevado)
        // [Aquí el motor dibuja el carrusel con física de animación lerp]

        // 3. Indicador minimalista de eliminación (0s a 3s verde -> rojo)
        if (dpad_down_hold_timer > 0.0f) {
            draw_delete_progress_bar(dpad_down_hold_timer / HOLD_DELETE_TIME);
        }

        vita2d_end_drawing();
        vita2d_swap_buffers();
    }

    vita2d_fini();
    sceKernelExitProcess(0);
    return 0;
}
