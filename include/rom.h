#pragma once

#include "default.h"

typedef struct ROM {
    u8* ines_hdr; // 16 bytes
    u8* prgrom;
    u8* chrrom;
    u64 prgsize; // just the size of rom
    u64 chrsize; // just the size of rom
    u8* raw; // the raw rom pointer, should be the same as ines_hdr for NOW
} ROM;

void load_rom(const char* path);
