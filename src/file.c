#include "rom.h"
#include "state.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void load_rom(const char* path) {
    FILE* rom_f = fopen(path, "rb");
    if (!rom_f) {
        printf("rom load failed\n");
        return;
    }

    fseek(rom_f, 0, SEEK_END);
    if (ftell(rom_f) > 16384 * 16384) {
        printf("rom too big\n");
        return;
    }
    u64 length = ftell(rom_f);
    fseek(rom_f, 0, SEEK_SET);

    u8* rom = malloc(length);

    (void)fread(rom, 1, length, rom_f);

    memory.rom.ines_hdr = rom;
    memory.rom.raw = rom;
    memory.rom.prgsize = memory.rom.ines_hdr[4] * 16384;
    memory.rom.chrsize = memory.rom.ines_hdr[5] * 8192;

    u8* prgrom = malloc(memory.rom.prgsize);
    u8* chrrom = malloc(memory.rom.chrsize);

    memory.rom.prgrom = prgrom;
    memory.rom.chrrom = chrrom;

    memcpy(prgrom, (rom + 0x10), memory.rom.prgsize);
    memcpy(chrrom, (rom + 0x10 + memory.rom.prgsize), memory.rom.chrsize);

    fclose(rom_f);
}
