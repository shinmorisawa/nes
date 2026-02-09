#pragma once

#include "default.h"
#include "rom.h"

typedef struct Flags {
    bool carry;
    bool zero;
    bool interrupt_disable;
    bool decimal;
    bool overflow;
    bool negative;
} Flags;

typedef struct CPU {
    u16 pc;
    u8 a, x, y;
    bool is_halted;
    Flags flags;
    u8 sp;
    u16 address_bus;
    bool do_nmi;
} CPU;

typedef struct Memory {
    u8 ram[0x800];
    ROM rom;
} Memory;

typedef struct PPU {
    bool write_latch;

    u16 address_bus;

    u16 t;
    u16 v;
    u8 vram[0x800];
    u8 palette[0x20];
    u8 read_buffer;

    int dot; // for the crt
    int scanline; // for the crt

    bool is_vblank;
    bool px_mask_bg;
    bool px_mask_sprites;
    bool render_bg;
    bool render_sprites;

    u8 nametable_select;
    bool inc_32;
    bool sprite_pattern_table;
    bool bg_pattern_table;
    bool use_8x16_sprites;
    bool enable_nmi;
    bool nmi_level;

    u16 shift_pattern_l;
    u16 shift_pattern_h;

    u16 shift_attr_l;
    u16 shift_attr_h;

    // 8step
    u8 pattern_l_bitplane;
    u8 pattern_h_bitplane;
    u8 attribute;
    u8 step_temp;
    u8 next_char;

    u8 scroll_fine_x;
    u8 scroll_fine_y;
} PPU;

extern Memory memory;
extern CPU cpu;
extern PPU ppu;
