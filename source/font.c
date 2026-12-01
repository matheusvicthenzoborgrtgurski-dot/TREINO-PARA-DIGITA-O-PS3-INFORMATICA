#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ppu-types.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include "font.h"
#include "fb_text.h"

/* Face ativo compartilhado com o renderizador/cache de glifos. */
FT_Face g_ft_face = NULL;
static FT_Face g_active_face = NULL;

#define FONT_INTER_PATH "/dev_hdd0/game/TYPING01_/USRDIR/fonts/Inter-Regular.ttf"
#define FONT_ORBITRON_PATH "/dev_hdd0/game/TYPING01_/USRDIR/fonts/Orbitron[wght].ttf"
#define FONT_INTER_APPHOME "/app_home/USRDIR/fonts/Inter-Regular.ttf"
#define FONT_ORBITRON_APPHOME "/app_home/USRDIR/fonts/Orbitron[wght].ttf"
#define FONT_INTER_APPHOME_ROOT "/app_home/fonts/Inter-Regular.ttf"
#define FONT_ORBITRON_APPHOME_ROOT "/app_home/fonts/Orbitron[wght].ttf"

static FT_Library g_font_library = NULL;
static FT_Face g_inter = NULL;
static FT_Face g_orbitron = NULL;
static int g_font_ready = 0;
static FT_Error g_open_results[3] = {-1, -1, -1};

/*
 * Carrega diretamente pelo caminho, usando o mesmo mecanismo FreeType
 * FT_New_Face que ja foi validado no aplicativo PS3 CHATGPT.
 * Nao usa sysLv2FsOpen nem copia a fonte para memoria manualmente.
 */
static int load_face(FT_Face *face,
                     const char *path_a, const char *path_b,
                     const char *path_c)
{
    const char *paths[3] = {path_a, path_b, path_c};
    int i;

    for (i = 0; i < 3; ++i) {
        g_open_results[i] = FT_New_Face(g_font_library, paths[i], 0, face);
        if (g_open_results[i] == 0)
            return 0;
    }

    return 1000 + (int)g_open_results[2];
}

int font_runtime_init(void)
{
    int error;

    if (g_font_ready)
        return 0;

    error = (int)FT_Init_FreeType(&g_font_library);
    if (error != 0) {
        g_font_library = NULL;
        printf("font: FT_Init_FreeType failed (%d)\n", error);
        return -(1000 + error);
    }

    error = load_face(&g_inter, FONT_INTER_PATH,
                      FONT_INTER_APPHOME, FONT_INTER_APPHOME_ROOT);
    if (error != 0) {
        printf("font: Inter FT_New_Face failed (%d)\n", error);
        font_runtime_shutdown();
        return -(2000 + error);
    }

    /*
     * Orbitron e opcional: se nao estiver acessivel no PS3,
     * mantem a Inter ativa para todos os textos e titulos.
     */
    error = load_face(&g_orbitron, FONT_ORBITRON_PATH,
                      FONT_ORBITRON_APPHOME, FONT_ORBITRON_APPHOME_ROOT);
    if (error != 0) {
        g_orbitron = NULL;
        printf("font: Orbitron indisponivel (%d); usando Inter\n", error);
    }

    g_font_ready = 1;
    printf("font: Inter TTF carregada; Orbitron opcional\n");
    return 0;
}

void font_runtime_shutdown(void)
{
    fb_text_reset();
    g_ft_face = NULL;
    g_active_face = NULL;
    if (g_orbitron != NULL) {
        (void)FT_Done_Face(g_orbitron);
        g_orbitron = NULL;
    }
    if (g_inter != NULL) {
        (void)FT_Done_Face(g_inter);
        g_inter = NULL;
    }
    if (g_font_library != NULL) {
        (void)FT_Done_FreeType(g_font_library);
        g_font_library = NULL;
    }
    g_font_ready = 0;
}

int font_runtime_ready(void)
{
    return g_font_ready;
}

void font_runtime_open_results(int *a, int *b, int *c)
{
    if (a != NULL) *a = (int)g_open_results[0];
    if (b != NULL) *b = (int)g_open_results[1];
    if (c != NULL) *c = (int)g_open_results[2];
}

int font_draw_text(unsigned int *pixels, int width, int height,
                   int x, int y, unsigned int pixel_size,
                   unsigned int color, const char *text, int heading)
{
    FT_Face face = (heading && g_orbitron != NULL) ? g_orbitron : g_inter;

    if (!g_font_ready || face == NULL || pixels == NULL || text == NULL ||
        width <= 0 || height <= 0 || pixel_size == 0)
        return -1;

    /*
     * O cache usa uma face por vez. Ao alternar Inter/Orbitron, limpamos
     * os glifos para nunca reutilizar pixels da fonte anterior.
     */
    if (g_active_face != face) {
        g_active_face = face;
        g_ft_face = face;
        fb_text_reset();
    }

    fb_set_clip(0, 0, width, height);
    return fb_freetype_draw_text(pixels, width, height, x, y,
                                 (int)pixel_size, color, text);
}
