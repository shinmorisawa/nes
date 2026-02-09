#pragma once

#include "default.h"
#include "state.h"

void reset(const char* rom_path);
void run(void);
int emulate_cpu(void);
void trace(CPU state, u8 opcode);
void hexdump(Memory memory);
