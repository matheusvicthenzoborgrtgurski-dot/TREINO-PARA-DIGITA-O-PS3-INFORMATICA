#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <png.h>
#include <ppu-types.h>
#include "ui_image.h"

int ui_image_load(UiImage *image, const char *path)
{
    png_image png;
    unsigned char *rgba;
    if (image == NULL || path == NULL)
        return -1;
    memset(image, 0, sizeof(*image));
    memset(&png, 0, sizeof(png));
    png.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_file(&png, path))
        return -2;
    if (png.width == 0 || png.height == 0 ||
        png.width > 4096 || png.height > 4096) {
        png_image_free(&png);
        return -3;
    }
    png.format = PNG_FORMAT_RGBA;
    rgba = (unsigned char *)malloc(PNG_IMAGE_SIZE(png));
    if (rgba == NULL) {
        png_image_free(&png);
        return -4;
    }
    if (!png_image_finish_read(&png, NULL, rgba, 0, NULL)) {
        free(rgba);
        png_image_free(&png);
        return -5;
    }
    image->width = png.width;
    image->height = png.height;
    image->rgba = rgba;
    png_image_free(&png);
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
