#pragma once

#include "default.h"

void graphics_init(void);
void graphics_draw(void);
void graphics_destroy(void);
void emulate_ppu(void);
void increment_scroll_y(void);
void reset_y_scroll(void);
void reset_x_scroll(void);
u8 read_ppu(u16 addr);
