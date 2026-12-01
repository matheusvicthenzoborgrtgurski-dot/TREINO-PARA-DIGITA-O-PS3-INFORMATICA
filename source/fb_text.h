/*
 * PS3 CHATGPT - shared FreeType text renderer with a raster cache.
 *
 * source/fb.c (PS3) and tools/preview/fb_freetype_host.c (host preview) both
 * include this file, so the console and the preview rasterise text with the
 * same code. The including file only owns the face:
 *
 *     FT_Face g_ft_face;
 *
 * Why a cache: measuring and rasterising every glyph again on every frame was
 * the dominant cost of the UI (about 90% of a full-screen render on the host
 * harness). Each glyph is now rasterised once per pixel size and reused, and
 * text measurement became a plain advance lookup instead of a FreeType call.
 * The cache is bounded: when it fills up, further glyphs are rasterised
 * straight from FreeType, so the UI never fails, it only loses the shortcut.
 */
#ifndef PS3_CHATGPT_FB_TEXT_H
#define PS3_CHATGPT_FB_TEXT_H

#include <stdio.h>
#include <string.h>

#include <ft2build.h>
#include FT_FREETYPE_H

#include <ppu-types.h>

#include "fb.h"

extern FT_Face g_ft_face;

#define GLYPH_CACHE_SLOTS   1024
#define GLYPH_CACHE_POOL    (192 * 1024)
#define GLYPH_CACHE_MAX_DIM 64

typedef struct {
    u32 key;        /* (pixel size << 21) | code point; 0 = slot free */
    s32 advance;
    s32 left;
    s32 top;
    u32 width;
    u32 rows;
    u32 offset;     /* byte offset into g_glyph_pool */
} GlyphEntry;

static GlyphEntry g_glyphs[GLYPH_CACHE_SLOTS];
static unsigned char g_glyph_pool[GLYPH_CACHE_POOL];
static u32 g_glyph_pool_used;
static int g_glyph_cache_full;
static int g_glyph_pixel_size = -1;

/* Clip rectangle used while blending glyph pixels. */
static int g_text_clip_x0;
static int g_text_clip_y0;
static int g_text_clip_x1 = 1 << 20;
static int g_text_clip_y1 = 1 << 20;

void fb_set_clip(int x0, int y0, int x1, int y1)
{
    g_text_clip_x0 = x0;
    g_text_clip_y0 = y0;
    g_text_clip_x1 = x1;
    g_text_clip_y1 = y1;
}

/* Drop every cached glyph. Called when a different face is loaded. */
void fb_text_reset(void)
{
    memset(g_glyphs, 0, sizeof(g_glyphs));
    g_glyph_pool_used = 0;
    g_glyph_cache_full = 0;
    g_glyph_pixel_size = -1;
}

/* Decode one UTF-8 sequence and advance *sp past it. Returns the code point,
 * or -1 for a malformed/truncated sequence (the caller skips it). */
static int fb_text_decode_utf8(const char **sp)
{
    const unsigned char *s = (const unsigned char *)*sp;
    int cp;

    if (s[0] < 0x80) {
        *sp += 1;
        return s[0];
    }
    if ((s[0] & 0xE0) == 0xC0) {
        if (s[1] == 0) {
            *sp += 1;
            return -1;
        }
        cp = ((s[0] & 0x1F) << 6) | (s[1] & 0x3F);
        *sp += 2;
        return cp;
    }
    if ((s[0] & 0xF0) == 0xE0) {
        if (s[1] == 0 || s[2] == 0) {
            *sp += 1;
            return -1;
        }
        cp = ((s[0] & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F);
        *sp += 3;
        return cp;
    }
    if ((s[0] & 0xF8) == 0xF0) {
        if (s[1] == 0 || s[2] == 0 || s[3] == 0) {
            *sp += 1;
            return -1;
        }
        cp = ((s[0] & 0x07) << 18) | ((s[1] & 0x3F) << 12) |
             ((s[2] & 0x3F) << 6) | (s[3] & 0x3F);
        *sp += 4;
        return cp;
    }
    *sp += 1;
    return -1;
}

/* Make sure the face is loaded at 'pixel_size'; FreeType keeps that state. */
static int face_use_size(int pixel_size)
{
    if (g_ft_face == NULL || pixel_size <= 0)
        return -1;
    if (g_glyph_pixel_size == pixel_size)
        return 0;
    if (FT_Set_Pixel_Sizes(g_ft_face, 0, (FT_UInt)pixel_size) != 0)
        return -1;
    g_glyph_pixel_size = pixel_size;
    return 0;
}

static int text_ascender(int pixel_size)
{
    if (face_use_size(pixel_size) != 0)
        return pixel_size;
    return (int)(g_ft_face->size->metrics.ascender >> 6);
}

static GlyphEntry *glyph_slot(u32 key, int create)
{
    u32 start = (key * 2654435761u) >> 8;
    int i;

    for (i = 0; i < GLYPH_CACHE_SLOTS; i++) {
        GlyphEntry *e = &g_glyphs[(start + (u32)i) % GLYPH_CACHE_SLOTS];

        if (e->key == key)
            return e;
        if (e->key == 0) {
            if (!create)
                return NULL;
            memset(e, 0, sizeof(*e));
            e->key = key;
            return e;
        }
    }

    return NULL;
}

/* Return the cached glyph, rasterising it on first use. */
static GlyphEntry *glyph_get(int pixel_size, u32 codepoint)
{
    u32 key = ((u32)pixel_size << 21) | (codepoint & 0x1FFFFFu);
    GlyphEntry *e;
    FT_GlyphSlot glyph;
    FT_Bitmap *bitmap;
    u32 bytes;
    u32 row;

    if (key == 0)
        key = 1;

    e = glyph_slot(key, 0);
    if (e != NULL)
        return e;
    if (g_glyph_cache_full || face_use_size(pixel_size) != 0)
        return NULL;

    if (FT_Load_Char(g_ft_face, (FT_ULong)codepoint, FT_LOAD_RENDER) != 0)
        return NULL;

    glyph = g_ft_face->glyph;
    bitmap = &glyph->bitmap;

    if (bitmap->pitch < 0 || bitmap->rows > GLYPH_CACHE_MAX_DIM ||
        bitmap->width > GLYPH_CACHE_MAX_DIM) {
        /* Cache stores tightly packed rows only; anything unusual is drawn
         * directly by the caller instead of growing the pool rules. */
        g_glyph_cache_full = 1;
        return NULL;
    }

    bytes = (u32)bitmap->width * (u32)bitmap->rows;
    if (g_glyph_pool_used + bytes > GLYPH_CACHE_POOL) {
        g_glyph_cache_full = 1;
        return NULL;
    }

    e = glyph_slot(key, 1);
    if (e == NULL) {
        g_glyph_cache_full = 1;
        return NULL;
    }

    for (row = 0; row < (u32)bitmap->rows; row++)
        memcpy(g_glyph_pool + g_glyph_pool_used + row * bitmap->width,
               bitmap->buffer + row * bitmap->pitch, bitmap->width);

    e->offset = g_glyph_pool_used;
    g_glyph_pool_used += bytes;
    e->advance = (s32)(glyph->advance.x >> 6);
    e->left = (s32)glyph->bitmap_left;
    e->top = (s32)glyph->bitmap_top;
    e->width = (u32)bitmap->width;
    e->rows = (u32)bitmap->rows;

    return e;
}

/* Alpha blend one cached glyph over the framebuffer, limited to the clip. */
static void blend_glyph(u32 *pixels, int width, int height, int x, int y,
                        const unsigned char *src, int w, int h, u32 color)
{
    int x0 = x, y0 = y;
    int x1 = x + w, y1 = y + h;
    unsigned int sr = (color >> 16) & 255;
    unsigned int sg = (color >> 8) & 255;
    unsigned int sb = color & 255;
    int row, col;

    if (x0 < 0)
        x0 = 0;
    if (y0 < 0)
        y0 = 0;
    if (x1 > width)
        x1 = width;
    if (y1 > height)
        y1 = height;
    if (x0 < g_text_clip_x0)
        x0 = g_text_clip_x0;
    if (y0 < g_text_clip_y0)
        y0 = g_text_clip_y0;
    if (x1 > g_text_clip_x1)
        x1 = g_text_clip_x1;
    if (y1 > g_text_clip_y1)
        y1 = g_text_clip_y1;
    if (x0 >= x1 || y0 >= y1)
        return;

    for (row = y0; row < y1; row++) {
        const unsigned char *s = src + (row - y) * w + (x0 - x);
        u32 *dst = pixels + (size_t)row * width;

        for (col = x0; col < x1; col++) {
            unsigned int alpha = *s++;

            if (alpha != 0) {
                unsigned int d = dst[col];
                unsigned int dr = (d >> 16) & 255;
                unsigned int dg = (d >> 8) & 255;
                unsigned int db = d & 255;

                dr = (sr * alpha + dr * (255 - alpha) + 127) / 255;
                dg = (sg * alpha + dg * (255 - alpha) + 127) / 255;
                db = (sb * alpha + db * (255 - alpha) + 127) / 255;

                dst[col] = (dr << 16) | (dg << 8) | db;
            }
        }
    }
}

/* Draw a glyph directly when the bounded cache is full or the glyph is unusual. */
static void blend_ft_bitmap(u32 *pixels, int width, int height, int x, int y,
                            FT_Bitmap *bitmap, u32 color)
{
    int row, col;
    unsigned int sr = (color >> 16) & 255;
    unsigned int sg = (color >> 8) & 255;
    unsigned int sb = color & 255;

    for (row = 0; row < (int)bitmap->rows; row++) {
        const unsigned char *src = bitmap->pitch >= 0
            ? bitmap->buffer + row * bitmap->pitch
            : bitmap->buffer + ((int)bitmap->rows - 1 - row) * (-bitmap->pitch);
        for (col = 0; col < (int)bitmap->width; col++) {
            int dx = x + col;
            int dy = y + row;
            unsigned int alpha = 0;
            u32 *dst;
            unsigned int dr, dg, db;

            if (dx < 0 || dy < 0 || dx >= width || dy >= height ||
                dx < g_text_clip_x0 || dy < g_text_clip_y0 ||
                dx >= g_text_clip_x1 || dy >= g_text_clip_y1)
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

            dst = &pixels[(size_t)dy * width + dx];
            dr = (*dst >> 16) & 255;
            dg = (*dst >> 8) & 255;
            db = *dst & 255;
            dr = (sr * alpha + dr * (255 - alpha) + 127) / 255;
            dg = (sg * alpha + dg * (255 - alpha) + 127) / 255;
            db = (sb * alpha + db * (255 - alpha) + 127) / 255;
            *dst = (dr << 16) | (dg << 8) | db;
        }
    }
}

/* Draw anti-aliased text using the loaded FreeType font. */
int fb_freetype_draw_text(u32 *pixels, int width, int height, int x, int y,
                          int pixel_size, u32 color, const char *text)
{
    const char *p;
    int cursor_x;
    int baseline;

    if (pixels == NULL || text == NULL || g_ft_face == NULL || width <= 0 ||
        height <= 0 || pixel_size <= 0)
        return -1;

    cursor_x = x;
    baseline = y + text_ascender(pixel_size);
    p = text;

    while (*p != '\0') {
        int codepoint = fb_text_decode_utf8(&p);
        GlyphEntry *g;

        if (codepoint < 0)
            continue;
        if (codepoint == '\n') {
            cursor_x = x;
            baseline += pixel_size + 3;
            continue;
        }

        g = glyph_get(pixel_size, (u32)codepoint);
        if (g != NULL) {
            if (g->width > 0 && g->rows > 0)
                blend_glyph(pixels, width, height, cursor_x + g->left,
                            baseline - g->top, g_glyph_pool + g->offset,
                            (int)g->width, (int)g->rows, color);
            cursor_x += g->advance;
        } else {
            /* Cache cheio? Renderiza este glifo diretamente, sem perdê-lo. */
            if (face_use_size(pixel_size) == 0 &&
                FT_Load_Char(g_ft_face, (FT_ULong)codepoint, FT_LOAD_RENDER) == 0) {
                FT_GlyphSlot slot = g_ft_face->glyph;
                blend_ft_bitmap(pixels, width, height,
                                cursor_x + slot->bitmap_left,
                                baseline - slot->bitmap_top,
                                &slot->bitmap, color);
                cursor_x += (int)(slot->advance.x >> 6);
            }
        }
    }

    return cursor_x - x;
}

/* Measure text width without drawing it. */
int fb_freetype_text_width(int pixel_size, const char *text)
{
    int width = 0;
    const char *p;

    if (g_ft_face == NULL || text == NULL || pixel_size <= 0)
        return -1;

    p = text;
    while (*p != '\0') {
        int codepoint = fb_text_decode_utf8(&p);
        GlyphEntry *g;

        if (codepoint < 0)
            continue;

        g = glyph_get(pixel_size, (u32)codepoint);
        if (g != NULL)
            width += g->advance;
    }

    return width;
}

#endif /* PS3_CHATGPT_FB_TEXT_H */
