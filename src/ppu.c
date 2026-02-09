#include "ppu.h"
#include "state.h"
#include <raylib.h>
#include <stdio.h>

Color tilemap[256 * 240];
static Texture2D screen;

PPU ppu = {0};

static const Color palette[0x40] = {
    (Color) { .r = 0x65, .g = 0x65, .b = 0x65 }, (Color) { .r = 0x00, .g = 0x2A, .b = 0x84 }, (Color) { .r = 0x15, .g = 0x13, .b = 0xA2 }, (Color) { .r = 0x3A, .g = 0x01, .b = 0x9E },
    (Color) { .r = 0x59, .g = 0x00, .b = 0x7A }, (Color) { .r = 0x6A, .g = 0x00, .b = 0x3E }, (Color) { .r = 0x68, .g = 0x08, .b = 0x53 }, (Color) { .r = 0x1D, .g = 0x00, .b = 0x32 },
    (Color) { .r = 0x34, .g = 0x00, .b = 0x0D }, (Color) { .r = 0x46, .g = 0x00, .b = 0x00 }, (Color) { .r = 0x4F, .g = 0x00, .b = 0x00 }, (Color) { .r = 0x4C, .g = 0x09, .b = 0x00 },
    (Color) { .r = 0x3F, .g = 0x4B, .b = 0x00 }, (Color) { .r = 0x00, .g = 0x00, .b = 0x00 }, (Color) { .r = 0x00, .g = 0x00, .b = 0x00 }, (Color) { .r = 0x00, .g = 0x00, .b = 0x00 },

    (Color) { .r = 0xAE, .g = 0xAE, .b = 0xAE }, (Color) { .r = 0x17, .g = 0x5F, .b = 0xD6 }, (Color) { .r = 0x43, .g = 0x41, .b = 0xFF }, (Color) { .r = 0x75, .g = 0x29, .b = 0xFA },
    (Color) { .r = 0x9E, .g = 0x1D, .b = 0xCA }, (Color) { .r = 0xB4, .g = 0x20, .b = 0x7B }, (Color) { .r = 0xB1, .g = 0x33, .b = 0x22 }, (Color) { .r = 0x96, .g = 0x4E, .b = 0x00 },
    (Color) { .r = 0x6A, .g = 0x6C, .b = 0x00 }, (Color) { .r = 0x39, .g = 0x84, .b = 0x00 }, (Color) { .r = 0x0F, .g = 0x90, .b = 0x00 }, (Color) { .r = 0x00, .g = 0x8D, .b = 0x33 },
    (Color) { .r = 0x00, .g = 0x7B, .b = 0x8C }, (Color) { .r = 0x00, .g = 0x00, .b = 0x00 }, (Color) { .r = 0x00, .g = 0x00, .b = 0x00 }, (Color) { .r = 0x00, .g = 0x00, .b = 0x00 },

    (Color) { .r = 0xFF, .g = 0xFF, .b = 0xFF }, (Color) { .r = 0x66, .g = 0xAF, .b = 0xFF }, (Color) { .r = 0x93, .g = 0x90, .b = 0xFF }, (Color) { .r = 0xC5, .g = 0x78, .b = 0xFF },
    (Color) { .r = 0xEE, .g = 0x6C, .b = 0xFF }, (Color) { .r = 0xFF, .g = 0x6F, .b = 0xCA }, (Color) { .r = 0xFF, .g = 0x82, .b = 0x71 }, (Color) { .r = 0xE6, .g = 0x9E, .b = 0x25 },
    (Color) { .r = 0xBA, .g = 0xBC, .b = 0x00 }, (Color) { .r = 0x88, .g = 0xD5, .b = 0x01 }, (Color) { .r = 0x5E, .g = 0xE1, .b = 0x32 }, (Color) { .r = 0x47, .g = 0xDD, .b = 0x82 },
    (Color) { .r = 0x4A, .g = 0xCB, .b = 0xDC }, (Color) { .r = 0x4E, .g = 0x4E, .b = 0x4E }, (Color) { .r = 0x00, .g = 0x00, .b = 0x00 }, (Color) { .r = 0x00, .g = 0x00, .b = 0x00 },

    (Color) { .r = 0xFF, .g = 0xFF, .b = 0xFF }, (Color) { .r = 0xC0, .g = 0xDE, .b = 0xFF }, (Color) { .r = 0xD2, .g = 0xD1, .b = 0xFF }, (Color) { .r = 0xE7, .g = 0xC7, .b = 0xFF },
    (Color) { .r = 0xF8, .g = 0xC2, .b = 0xFF }, (Color) { .r = 0xFF, .g = 0xC3, .b = 0xE9 }, (Color) { .r = 0xFF, .g = 0xCB, .b = 0xC4 }, (Color) { .r = 0xF5, .g = 0xD7, .b = 0xA5 },
    (Color) { .r = 0xE2, .g = 0xE3, .b = 0x94 }, (Color) { .r = 0xCE, .g = 0xED, .b = 0x96 }, (Color) { .r = 0xBC, .g = 0xF2, .b = 0xAA }, (Color) { .r = 0xB3, .g = 0xF1, .b = 0xCB },
    (Color) { .r = 0xB4, .g = 0xE9, .b = 0xF0 }, (Color) { .r = 0xB6, .g = 0xB6, .b = 0xB6 }, (Color) { .r = 0x00, .g = 0x00, .b = 0x00 }, (Color) { .r = 0x00, .g = 0x00, .b = 0x00 },
};

void graphics_init(void) {
    printf("%zu\n", sizeof(tilemap)); // should be 256*240*4 = 245760
    const int screen_width = 256 * 4;
    const int screen_height = 240 * 4;

    InitWindow(screen_width, screen_height, "tryh4rdnes");
    SetTargetFPS(60);

    screen = LoadTextureFromImage(GenImageColor(256, 240, WHITE));
}

void graphics_draw(void) {
    UpdateTexture(screen, tilemap);
    BeginDrawing();
    ClearBackground(RED);
    DrawTextureEx(screen, (Vector2) { 0, 0 }, 0.0f, 4.0f, WHITE);
    DrawFPS(10, 10);
    EndDrawing();
}

void graphics_destroy(void) {
    CloseWindow();
}

void increment_scroll_y(void) {
    if ((ppu.v & 0x7000) != 0x7000) {
        ppu.v += 0x1000;
    } else {
        ppu.v &= 0xFFF;
        int y = (ppu.v & 0x03E0) >> 5;
        if (y == 29) {
            y = 0;
            ppu.v ^= 0x800;
        } else {
            y++;
            y &= 0x1F;
        }
        ppu.v = (u16)((ppu.v & 0xFC1F) | (y << 5));
    }
}

void reset_y_scroll(void) {
    ppu.v = (u16)((ppu.v & 0b0000010000011111) | (ppu.t & 0b0111101111100000));
}

void reset_x_scroll(void) {
    ppu.v = (u16)((ppu.v & 0b0111101111100000) | (ppu.t & 0b0000010000011111));
}

void emulate_ppu(void) {
    if (ppu.dot == 1 && ppu.scanline == 241) {
        ppu.is_vblank = true;
    } else if (ppu.dot == 1 && ppu.scanline == 261) {
        ppu.is_vblank = false;
    }


    if (ppu.scanline < 240 || ppu.scanline == 261) {
       if ((ppu.dot > 0 && ppu.dot <= 256) || (ppu.dot > 320 && ppu.dot <= 336)) {
            if (ppu.render_bg || ppu.render_sprites) {
                if (ppu.render_bg) {
                    ppu.shift_pattern_l <<= 1;
                    ppu.shift_pattern_h <<= 1;
                    ppu.shift_attr_l <<= 1;
                    ppu.shift_attr_h <<= 1;
                }

                u8 cycle_tick = (u8)((ppu.dot - 1) & 7);
                switch (cycle_tick) {
                    case 0:
                        ppu.shift_pattern_l = (u16)(ppu.shift_pattern_l & 0xFF00) | ppu.pattern_l_bitplane;
                        ppu.shift_pattern_h = (u16)(ppu.shift_pattern_h & 0xFF00) | ppu.pattern_h_bitplane;
                        ppu.shift_attr_l    = (u16)(ppu.shift_attr_l    & 0xFF00) | ((ppu.attribute & 1) == 1 ? 0xFF : 0x00);
                        ppu.shift_attr_h    = (u16)(ppu.shift_attr_h    & 0xFF00) | ((ppu.attribute & 2) == 2 ? 0xFF : 0x00);
                        ppu.address_bus = (u16)(0x2000 | (ppu.v & 0x0FFF));
                        ppu.step_temp = read_ppu(ppu.address_bus);
                        break;
                    case 1:
                        ppu.next_char = ppu.step_temp;
                        break;
                    case 2:
                        ppu.address_bus = (u16)(0x23C0 | (ppu.v & 0x0C00) | ((ppu.v >> 4) & 0x38) | ((ppu.v >> 2) & 0x07));
                        ppu.step_temp = read_ppu(ppu.address_bus);
                        break;
                    case 3:
                        ppu.attribute = ppu.step_temp;
                        if ((ppu.v & 3) >= 2) {
                            ppu.attribute = (u8)(ppu.attribute >> 2);
                        }
                        if ((((ppu.v & 0b0000001111100000) >> 5) & 3) >= 2) {
                            ppu.attribute = (u8)(ppu.attribute >> 4);
                        }
                        ppu.attribute = (u8)(ppu.attribute & 3);
                        break;
                    case 4:
                        ppu.address_bus = (u16)(((ppu.v & 0b0111000000000000) >> 12) | ppu.next_char * 16 | (ppu.bg_pattern_table ? 0x1000 : 0));
                        ppu.step_temp = read_ppu(ppu.address_bus);
                        break;
                    case 5:
                        ppu.pattern_l_bitplane = ppu.step_temp;
                        ppu.address_bus += 8;
                        break;
                    case 6:
                        ppu.step_temp = read_ppu(ppu.address_bus);
                        break;
                    case 7:
                        ppu.pattern_h_bitplane = ppu.step_temp;
                        if ((ppu.v & 0x001F) == 31) {
                            ppu.v &= 0xFFE0;
                            ppu.v ^= 0x0400;
                        } else {
                            ppu.v++;
                        }
                        break;
                }
            }
        }
    }

    if (ppu.dot == 257) {
        reset_x_scroll();
    }

    if (ppu.dot == 257 && ppu.scanline < 240) {
        increment_scroll_y();
    }

    if (ppu.dot >= 280 && ppu.dot <= 304 && ppu.scanline == 261) {
        reset_y_scroll();
    }

    if (ppu.scanline < 241 && ppu.dot > 0 && ppu.dot <= 256) {
        u8 palette_h = 0;
        u8 palette_l = 0;
        if (ppu.render_bg && (ppu.dot > 8 || ppu.px_mask_bg)) {
            u8 col0 = (u8)((ppu.shift_pattern_l >> (15 - ppu.scroll_fine_x)) & 1);
            u8 col1 = (u8)((ppu.shift_pattern_h >> (15 - ppu.scroll_fine_x)) & 1);
            palette_l = (u8)((col1 << 1) | col0);

            u8 pal0 = (u8)(((ppu.shift_attr_l) >> (15 - ppu.scroll_fine_x)) & 1);
            u8 pal1 = (u8)(((ppu.shift_attr_h) >> (15 - ppu.scroll_fine_x)) & 1);
            palette_h = (u8)((pal1 << 1) | pal0);

            if (palette_l == 0 && palette_h != 0) {
                palette_h = 0;
            }
        }

        u8 index = (palette_h << 2) | palette_l;
        Color c = palette[ppu.palette[index & 0x3F]];
        c.a = 255;
        tilemap[(ppu.dot) + (ppu.scanline * 256)] = c;
    }

    if (ppu.dot > 341) {
        ppu.dot = 0;
        ppu.scanline++;
        if (ppu.scanline > 261) {
            ppu.scanline = 0;
        }
    }

    ppu.dot++;
}

u8 read_ppu(u16 addr) {
    if (addr < 0x2000) {
        return memory.rom.chrrom[addr];
    }

    if (addr < 0x3F00) {
        if ((memory.rom.ines_hdr[6] & 1) == 0) {
            return ppu.vram[(addr & 0x3FF) | (addr & 0x800) >> 1];
        } else {
            return ppu.vram[addr & 0x7FF];
        }
    }

    if ((addr & 3) == 0) {
        return ppu.palette[addr & 0x0F];
    } else {
        return ppu.palette[addr & 0x1F];
    }
}
