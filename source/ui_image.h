#ifndef PS3_TYPING_MASTER_UI_IMAGE_H
#define PS3_TYPING_MASTER_UI_IMAGE_H

#include <ppu-types.h>

typedef struct {
    u32 width;
    u32 height;
    unsigned char *rgba;
} UiImage;

/* PNG RGBA loader. Returns 0 on success; missing assets are non-fatal. */
int ui_image_load(UiImage *image, const char *path);
void ui_image_free(UiImage *image);
/* Alpha-blended, aspect-preserving cover draw (downscales large source art). */
void ui_image_draw_cover(const UiImage *image, u32 *pixels,
                         int screen_width, int screen_height);
/* Draw a PNG at a fixed position and size with alpha blending. */
void ui_image_draw_at(const UiImage *image, u32 *pixels,
                      int screen_width, int screen_height,
                      int x, int y, int width, int height);

#endif
