#ifndef PS3_TYPING_MASTER_FONT_H
#define PS3_TYPING_MASTER_FONT_H

/* Inicializa e encerra o runtime FreeType do PPU. */
int font_runtime_init(void);
void font_runtime_shutdown(void);
int font_runtime_ready(void);

#endif
