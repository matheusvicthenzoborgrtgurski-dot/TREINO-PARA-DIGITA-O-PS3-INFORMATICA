#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <png.h>
#include <ppu-types.h>
#include "ui_image.h"

int ui_image_load(UiImage *image, const char *path)
{
    FILE *file;
    png_structp png_ptr;
    png_infop info_ptr;
    png_bytep *rows = NULL;
    unsigned char *rgba = NULL;
    png_uint_32 width, height, y;
    int bit_depth, color_type, has_trns;

    if (image == NULL || path == NULL)
        return -1;
    memset(image, 0, sizeof(*image));

    file = fopen(path, "rb");
    if (file == NULL)
        return -2;

    png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (png_ptr == NULL) {
        fclose(file);
        return -3;
    }
    info_ptr = png_create_info_struct(png_ptr);
    if (info_ptr == NULL) {
        png_destroy_read_struct(&png_ptr, NULL, NULL);
        fclose(file);
        return -4;
    }

    if (setjmp(png_jmpbuf(png_ptr))) {
        if (rows != NULL) free(rows);
        if (rgba != NULL) free(rgba);
        png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
        fclose(file);
        return -5;
    }

    png_init_io(png_ptr, file);
    png_read_info(png_ptr, info_ptr);
    width = png_get_image_width(png_ptr, info_ptr);
    height = png_get_image_height(png_ptr, info_ptr);
    bit_depth = png_get_bit_depth(png_ptr, info_ptr);
    color_type = png_get_color_type(png_ptr, info_ptr);
    has_trns = png_get_valid(png_ptr, info_ptr, PNG_INFO_tRNS) != 0;

    if (width == 0 || height == 0 || width > 4096 || height > 4096)
        png_error(png_ptr, "unsupported PNG dimensions");

    if (bit_depth == 16)
        png_set_strip_16(png_ptr);
    if (color_type == PNG_COLOR_TYPE_PALETTE)
        png_set_palette_to_rgb(png_ptr);
    if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8)
        png_set_expand_gray_1_2_4_to_8(png_ptr);
    if (has_trns)
        png_set_tRNS_to_alpha(png_ptr);
    if (color_type == PNG_COLOR_TYPE_GRAY ||
        color_type == PNG_COLOR_TYPE_GRAY_ALPHA)
        png_set_gray_to_rgb(png_ptr);
    if ((color_type & PNG_COLOR_MASK_ALPHA) == 0 && !has_trns)
        png_set_filler(png_ptr, 0xFF, PNG_FILLER_AFTER);

    (void)png_set_interlace_handling(png_ptr);
    png_read_update_info(png_ptr, info_ptr);
    if (png_get_rowbytes(png_ptr, info_ptr) != width * 4)
        png_error(png_ptr, "unexpected RGBA row size");

    rgba = (unsigned char *)malloc((size_t)width * (size_t)height * 4);
    rows = (png_bytep *)malloc((size_t)height * sizeof(png_bytep));
    if (rgba == NULL || rows == NULL)
        png_error(png_ptr, "out of memory");

    for (y = 0; y < height; ++y)
        rows[y] = rgba + (size_t)y * (size_t)width * 4;
    png_read_image(png_ptr, rows);
    png_read_end(png_ptr, info_ptr);

    free(rows);
    png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
    fclose(file);

    image->width = width;
    image->height = height;
    image->rgba = rgba;
    return 0;
}

void ui_image_free(UiImage *image)
{
    if (image == NULL)
        return;
    if (image->rgba != NULL)
        free(image->rgba);
    memset(image, 0, sizeof(*image));
}

void ui_image_draw_cover(const UiImage *image, u32 *pixels,
                         int screen_width, int screen_height)
{
    u32 x, y;
    u32 out_w, out_h, off_x, off_y;
    if (image == NULL || image->rgba == NULL || pixels == NULL ||
        screen_width <= 0 || screen_height <= 0)
        return;

    /* Cover the screen without distorting the source aspect ratio. */
    if ((u64)screen_width * image->height >
        (u64)screen_height * image->width) {
        out_w = (u32)screen_width;
        out_h = (u32)(((u64)image->height * out_w) / image->width);
    } else {
        out_h = (u32)screen_height;
        out_w = (u32)(((u64)image->width * out_h) / image->height);
    }
    off_x = (out_w - (u32)screen_width) / 2;
    off_y = (out_h - (u32)screen_height) / 2;

    for (y = 0; y < (u32)screen_height; ++y) {
        u32 sy = (u32)(((u64)(y + off_y) * image->height) / out_h);
        for (x = 0; x < (u32)screen_width; ++x) {
            u32 sx = (u32)(((u64)(x + off_x) * image->width) / out_w);
            const unsigned char *src =
                image->rgba + ((size_t)sy * image->width + sx) * 4;
            u32 *dst = &pixels[(size_t)y * (u32)screen_width + x];
            unsigned int a = src[3];
            if (a == 0)
                continue;
            if (a == 255) {
                *dst = ((u32)src[0] << 16) |
                       ((u32)src[1] << 8) | (u32)src[2];
            } else {
                unsigned int r = (*dst >> 16) & 255;
                unsigned int g = (*dst >> 8) & 255;
                unsigned int b = *dst & 255;
                r = (src[0] * a + r * (255 - a) + 127) / 255;
                g = (src[1] * a + g * (255 - a) + 127) / 255;
                b = (src[2] * a + b * (255 - a) + 127) / 255;
                *dst = (r << 16) | (g << 8) | b;
            }
        }
    }
}


void ui_image_draw_at(const UiImage *image, u32 *pixels,
                      int screen_width, int screen_height,
                      int x, int y, int width, int height)
{
    int dx, dy;
    if (image == NULL || image->rgba == NULL || pixels == NULL ||
        screen_width <= 0 || screen_height <= 0 ||
        width <= 0 || height <= 0)
        return;

    for (dy = 0; dy < height; ++dy) {
        int py = y + dy;
        u32 sy;
        if (py < 0 || py >= screen_height)
            continue;
        sy = (u32)(((u64)dy * image->height) / (u32)height);
        for (dx = 0; dx < width; ++dx) {
            int px = x + dx;
            u32 sx;
            const unsigned char *src;
            u32 *dst;
            unsigned int a, r, g, b;
            if (px < 0 || px >= screen_width)
                continue;
            sx = (u32)(((u64)dx * image->width) / (u32)width);
            src = image->rgba + ((size_t)sy * image->width + sx) * 4;
            a = src[3];
            if (a == 0)
                continue;
            dst = &pixels[(size_t)py * (u32)screen_width + (u32)px];
            if (a == 255) {
                *dst = ((u32)src[0] << 16) |
                       ((u32)src[1] << 8) | (u32)src[2];
            } else {
                r = (*dst >> 16) & 255;
                g = (*dst >> 8) & 255;
                b = *dst & 255;
                r = (src[0] * a + r * (255 - a) + 127) / 255;
                g = (src[1] * a + g * (255 - a) + 127) / 255;
                b = (src[2] * a + b * (255 - a) + 127) / 255;
                *dst = (r << 16) | (g << 8) | b;
            }
        }
    }
}
