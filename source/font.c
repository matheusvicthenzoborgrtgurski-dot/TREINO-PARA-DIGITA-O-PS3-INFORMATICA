#include <stdio.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include "font.h"

static FT_Library g_font_library = NULL;
static int g_font_ready = 0;

int font_runtime_init(void)
{
    FT_Error error;

    if (g_font_ready)
        return 0;

    error = FT_Init_FreeType(&g_font_library);
    if (error != 0) {
        g_font_library = NULL;
        g_font_ready = 0;
        printf("font: FT_Init_FreeType failed (%d)\n", (int)error);
        return -1;
    }

    g_font_ready = 1;
    printf("font: FreeType PPU runtime ready\n");
    return 0;
}

void font_runtime_shutdown(void)
{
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
