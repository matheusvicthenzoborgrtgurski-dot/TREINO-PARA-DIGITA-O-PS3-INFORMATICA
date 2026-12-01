#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ppu-types.h>
#include <sys/file.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include "font.h"

#define FONT_INTER_PATH "/dev_hdd0/game/TYPING01/USRDIR/fonts/Inter-Regular.ttf"
#define FONT_ORBITRON_PATH "/dev_hdd0/game/TYPING01/USRDIR/fonts/Orbitron[wght].ttf"
#define FONT_INTER_APPHOME "/app_home/fonts/Inter-Regular.ttf"
#define FONT_ORBITRON_APPHOME "/app_home/fonts/Orbitron[wght].ttf"
#define FONT_INTER_ROOT "/dev_hdd0/game/TYPING01/USRDIR/Inter-Regular.ttf"
#define FONT_ORBITRON_ROOT "/dev_hdd0/game/TYPING01/USRDIR/Orbitron[wght].ttf"

static FT_Library g_font_library = NULL;
static FT_Face g_inter = NULL;
static FT_Face g_orbitron = NULL;
static int g_font_ready = 0;
static s32 g_open_results[3] = {-1, -1, -1};
static FT_Byte *g_inter_data = NULL;
static FT_Byte *g_orbitron_data = NULL;

static int load_face_memory(FT_Face *face, FT_Byte **storage,
                            const char *path_a, const char *path_b,
                            const char *path_c)
{
    const char *paths[3] = {path_a, path_b, path_c};
    s32 fd = -1;
    s32 fs_result;
    u64 file_size = 0;
    u64 position = 0;
    u64 bytes_read = 0;
    int i;
    FT_Error error;

    /*
     * Use a interface LV2 do PSL1GHT diretamente.
     * Evita depender da camada stdio para abrir arquivos do HDD do PS3.
     */
    for (i = 0; i < 3; ++i) {
        fd = -1;
        fs_result = sysLv2FsOpen(paths[i], 0, &fd, 0, NULL, 0);
        g_open_results[i] = fs_result;
        if (fs_result == 0)
            break;
    }
    if (fd < 0)
        return 1;

    fs_result = sysLv2FsLSeek64(fd, 0, 2, &file_size);
    if (fs_result != 0 || file_size == 0 || file_size > 16ULL * 1024ULL * 1024ULL) {
        (void)sysLv2FsClose(fd);
        return 2;
    }

    fs_result = sysLv2FsLSeek64(fd, 0, 0, &position);
    if (fs_result != 0) {
        (void)sysLv2FsClose(fd);
        return 3;
    }

    *storage = (FT_Byte *)malloc((size_t)file_size);
    if (*storage == NULL) {
        (void)sysLv2FsClose(fd);
        return 4;
    }

    fs_result = sysLv2FsRead(fd, *storage, file_size, &bytes_read);
    (void)sysLv2FsClose(fd);
    if (fs_result != 0 || bytes_read != file_size) {
        free(*storage);
        *storage = NULL;
        return 5;
    }

    error = FT_New_Memory_Face(g_font_library, *storage,
                               (FT_Long)file_size, 0, face);
    if (error != 0) {
        free(*storage);
        *storage = NULL;
        return 1000 + (int)error;
    }
    return 0;
}

int font_runtime_init(void)
{
    int error;

    if (g_font_ready)
        return 0;

    error = (int)FT_Init_FreeType(&g_font_library);
    if (error != 0) {
        g_font_library = NULL;
        printf("font: FT_Init_FreeType failed (%d)\n", (int)error);
        return -(1000 + error);
    }

    error = load_face_memory(&g_inter, &g_inter_data,
                             FONT_INTER_PATH, FONT_INTER_APPHOME, FONT_INTER_ROOT);
    if (error != 0) {
        printf("font: Inter memory load failed (%d)\n", error);
        font_runtime_shutdown();
        return -(2000 + error);
    }

    error = load_face_memory(&g_orbitron, &g_orbitron_data,
                             FONT_ORBITRON_PATH, FONT_ORBITRON_APPHOME, FONT_ORBITRON_ROOT);
    if (error != 0) {
        printf("font: Orbitron memory load failed (%d)\n", error);
        font_runtime_shutdown();
        return -(3000 + error);
    }

    g_font_ready = 1;
    printf("font: Inter and Orbitron TTF loaded with FreeType\n");
    return 0;
}

void font_runtime_shutdown(void)
{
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
    if (g_inter_data != NULL) {
        free(g_inter_data);
        g_inter_data = NULL;
    }
    if (g_orbitron_data != NULL) {
        free(g_orbitron_data);
        g_orbitron_data = NULL;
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

static unsigned int blend_channel(unsigned int dst, unsigned int src, unsigned int alpha)
{
    return (src * alpha + dst * (255U - alpha) + 127U) / 255U;
}

static void draw_bitmap(FT_Bitmap *bitmap, int x, int y, int width, int height,
                        unsigned int color, unsigned int *pixels)
{
    int row, col;
    unsigned int sr = (color >> 16) & 255U;
    unsigned int sg = (color >> 8) & 255U;
    unsigned int sb = color & 255U;

    for (row = 0; row < (int)bitmap->rows; row++) {
        const unsigned char *src;
        int pitch = bitmap->pitch;
        if (pitch >= 0)
            src = bitmap->buffer + row * pitch;
        else
            src = bitmap->buffer + ((int)bitmap->rows - 1 - row) * (-pitch);

        for (col = 0; col < (int)bitmap->width; col++) {
            unsigned int alpha = 0;
            int dx = x + col;
            int dy = y + row;
            unsigned int *dst;
            unsigned int dr, dg, db;

            if (dx < 0 || dy < 0 || dx >= width || dy >= height)
                continue;

            if (bitmap->pixel_mode == FT_PIXEL_MODE_GRAY) {
                alpha = src[col];
                if (bitmap->num_grays > 1 && bitmap->num_grays != 256)
                    alpha = alpha * 255U / (bitmap->num_grays - 1U);
            } else if (bitmap->pixel_mode == FT_PIXEL_MODE_MONO) {
                alpha = (src[col >> 3] & (0x80U >> (col & 7))) ? 255U : 0U;
            }
            if (alpha == 0)
                continue;

            dst = &pixels[dy * width + dx];
            dr = (*dst >> 16) & 255U;
            dg = (*dst >> 8) & 255U;
            db = *dst & 255U;
            *dst = (blend_channel(dr, sr, alpha) << 16) |
                   (blend_channel(dg, sg, alpha) << 8) |
                    blend_channel(db, sb, alpha);
        }
    }
}

int font_draw_text(unsigned int *pixels, int width, int height,
                   int x, int y, unsigned int pixel_size,
                   unsigned int color, const char *text, int heading)
{
    FT_Face face = heading ? g_orbitron : g_inter;
    FT_UInt previous = 0;
    int start_x = x;
    const unsigned char *cursor;

    if (!g_font_ready || face == NULL || pixels == NULL || text == NULL ||
        width <= 0 || height <= 0 || pixel_size == 0)
        return -1;

    if (FT_Set_Pixel_Sizes(face, 0, pixel_size) != 0)
        return -1;

    for (cursor = (const unsigned char *)text; *cursor; cursor++) {
        FT_UInt glyph;
        FT_Vector delta;
        FT_GlyphSlot slot;
        unsigned int ch = *cursor;

        if (ch == '\n') {
            y += (int)pixel_size + 3;
            x = start_x;
            previous = 0;
            continue;
        }
        if (ch < 32 || ch > 126)
            continue;

        if (FT_Get_Char_Index(face, ch) == 0)
            continue;
        glyph = FT_Get_Char_Index(face, ch);

        if (previous != 0 && FT_HAS_KERNING(face)) {
            if (FT_Get_Kerning(face, previous, glyph, FT_KERNING_DEFAULT, &delta) == 0)
                x += (int)(delta.x >> 6);
        }

        if (FT_Load_Glyph(face, glyph, FT_LOAD_DEFAULT) != 0)
            continue;
        if (FT_Render_Glyph(face->glyph, FT_RENDER_MODE_NORMAL) != 0)
            continue;

        slot = face->glyph;
        draw_bitmap(&slot->bitmap,
                    x + slot->bitmap_left,
                    y + (int)(face->size->metrics.ascender >> 6) - slot->bitmap_top,
                    width, height, color, pixels);
        x += (int)(slot->advance.x >> 6);
        previous = glyph;
    }

    return 0;
}
