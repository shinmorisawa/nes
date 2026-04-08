#include "state.h"
#include "memory.h"
#include "ppu.h"

Memory memory = {0};

u8 read_mem(u16 addr) {
    if (addr < 0x2000) {
        return memory.ram[addr & 0x7FF];
    }

    if (addr >= 0x8000 && addr < (0x8000 + memory.rom.prgsize)) {
        return memory.rom.prgrom[addr - 0x8000];
    }

    if (addr < 0x4000) {
        addr = 0x2000 + (addr & 7);
        switch (addr) {
            case 0x2002:
                u8 ppu_status = 0;
                ppu_status |= (u8)(ppu.is_vblank ? 0x80 : 0);
                // ppu_status |= 0x40;
                ppu.is_vblank = false;
                return ppu_status;
            case 0x2007:
                u8 temp = ppu.read_buffer;
                
                if (ppu.v > 0x3F00) {
                    temp = read_ppu(ppu.v);
                } else {
                    ppu.read_buffer = read_ppu(ppu.v);
                }
                
                ppu.v += (u16)(ppu.inc_32 ? 32 : 1);
                ppu.v &= 0x3FFF;
                return temp;
            default:
                return 0;
        }
    }

    return 0x00;
}

static u16 temp_vram_addr;

void write_mem(u16 addr, u8 value) {
    if (addr < 0x2000) {
        memory.ram[addr & 0x7FF] = value;
    }

    if (addr < 0x4000) {
        addr &= 0x2007; // magic number!
        switch (addr) {
            case 0x2000: // PPUCTRL
                ppu.nametable_select = value & 3;
                ppu.inc_32 = (value & 4) != 0;
                ppu.sprite_pattern_table = (value & 8) != 0;
                ppu.bg_pattern_table = (value & 0x10) != 0;
                ppu.use_8x16_sprites = (value & 0x20) != 0;
                ppu.enable_nmi = (value & 0x80) != 0;
                break;
            case 0x2001: // PPUMASK
                ppu.px_mask_bg = (value & 0x2) != 0;
                ppu.px_mask_sprites = (value & 0x4) != 0;
                ppu.render_bg = (value & 0x8) != 0;
                ppu.render_sprites = (value & 0x10) != 0;
                break;
            case 0x2002: // PPUSTATUS
                break;
            case 0x2003: // OAMADDR
                break;
            case 0x2004: // OAMDATA
                break;
            case 0x2005: // PPUSCROLL
                if (!ppu.write_latch) {
                    ppu.scroll_fine_x = (u8)(value & 7);
                    temp_vram_addr = (u16)((temp_vram_addr & 0b0111111111100000) | (value >> 3));
                } else {
                    ppu.t = (u16)((temp_vram_addr & 0b0000110000011111) | (((value & 0xF8) << 2) | ((value & 7) << 12)));
                }
                ppu.write_latch = !ppu.write_latch;
                break;
            case 0x2006: // PPUADDR
                if (!ppu.write_latch) {
                    temp_vram_addr = (u16)((value & 0x3F) << 8);
                } else {
                    ppu.v = (u16)(temp_vram_addr | value);
                    ppu.t = ppu.v;
                }
                ppu.write_latch = !ppu.write_latch;
                break;
            case 0x2007: // PPUDATA
                if (ppu.v < 0x2000) {
                    if (memory.rom.ines_hdr[5] == 0) {
                        memory.rom.chrrom[ppu.v] = value;
                    } else {
                    }
                } else if (ppu.v < 0x3F00) {
                    if ((memory.rom.ines_hdr[6] & 1) == 0) {
                        // horizontal
                        ppu.vram[(ppu.v & 0x3FF) | (ppu.v & 0x800) >> 1] = value;
                    } else {
                        // vertical
                        ppu.vram[ppu.v & 0x7FF] = value;
                    }
                } else {
                    if ((ppu.v & 3) == 0) {
                        ppu.palette[ppu.v & 0x0F] = value;
                    } else {
                        ppu.palette[ppu.v & 0x1F] = value;
                    }
                }

                ppu.v += (u16)(ppu.inc_32 ? 32 : 1);
                ppu.v &= 0x3FFF;
                break;
        }
    }
}
