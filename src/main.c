#include "cpu.h"
#include "ppu.h"
#include <raylib.h>
#include <unistd.h>

#define MAX_CYCLE_PER_FRAME 29780 // for NTSC

bool logging = false; // enable tracelogs

int main(int argc, char** argv) {
    char* rom = "";
    if (argc != 2) {
        rom = "roms/1_Example.nes";
    } else {
        rom = argv[1];
    }

    reset(rom);
    graphics_init();
    int var = 0;
    while (!WindowShouldClose()) {
        for (int i = 0; i < MAX_CYCLE_PER_FRAME; i += var) {
            var = emulate_cpu();
        }

        graphics_draw();
    }

    graphics_destroy();

    return 0;
}
