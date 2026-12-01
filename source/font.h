#ifndef PS3_TYPING_MASTER_FONT_H
#define PS3_TYPING_MASTER_FONT_H

/* Inicializa FreeType e carrega as duas fontes TTF empacotadas no PKG. */
int font_runtime_init(void);
void font_runtime_shutdown(void);
int font_runtime_ready(void);
void font_runtime_open_results(int *a, int *b, int *c);

/* Renderiza texto antialias em XRGB; heading seleciona Orbitron, caso contrário Inter. */
int font_draw_text(unsigned int *pixels, int width, int height,
                   int x, int y, unsigned int pixel_size,
                   unsigned int color, const char *text, int heading);

#endif
