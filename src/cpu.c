#include "state.h"
#include "rom.h"
#include "memory.h"
#include "cpu.h"
#include "ppu.h"
#include <stdio.h>

extern bool logging;

CPU cpu = {0};

const char* opcodes[] = {
    "BRK","ORA","HLT","SLO","NOP","ORA","ASL","SLO","PHP","ORA","ASL","ANC","NOP","ORA","ASL","SLO",
    "BPL","ORA","HLT","SLO","NOP","ORA","ASL","SLO","CLC","ORA","NOP","SLO","NOP","ORA","ASL","SLO",
    "JSR","AND","HLT","RLA","BIT","AND","ROL","RLA","PLP","AND","ROL","ANC","BIT","AND","ROL","RLA",
    "BMI","AND","HLT","RLA","NOP","AND","ROL","RLA","SEC","AND","NOP","RLA","NOP","AND","ROL","RLA",
    "RTI","EOR","HLT","SRE","NOP","EOR","LSR","SRE","PHA","EOR","LSR","ALR","JMP","EOR","LSR","SRE",
    "BVC","EOR","HLT","SRE","NOP","EOR","LSR","SRE","CLI","EOR","NOP","SRE","NOP","EOR","LSR","SRE",
    "RTS","ADC","HLT","RRA","NOP","ADC","ROR","RRA","PLA","ADC","ROR","ARR","JMP","ADC","ROR","RRA",
    "BVS","ADC","HLT","RRA","NOP","ADC","ROR","RRA","SEI","ADC","NOP","RRA","NOP","ADC","ROR","RRA",
    "NOP","STA","NOP","SAX","STY","STA","STX","SAX","DEY","NOP","TXA","ANE","STY","STA","STX","SAX",
    "BCC","STA","HLT","SHA","STY","STA","STX","SAX","TYA","STA","TXS","SHS","SHY","STA","SHX","SHA",
    "LDY","LDA","LDX","LAX","LDY","LDA","LDX","LAX","TAY","LDA","TAX","LXA","LDY","LDA","LDX","LAX",
    "BCS","STA","HLT","LAX","LDY","LDA","LDX","LAX","CLV","LDA","TSX","LAE","LDY","LDA","LDX","LAX",
    "CPY","CMP","NOP","DCP","CPY","CMP","DEC","DCP","INY","CMP","DEX","AXS","CPY","CMP","DEC","DCP",
    "BNE","CMP","HLT","DCP","NOP","CMP","DEC","DPC","CLD","CMP","NOP","DCP","NOP","CMP","DEC","DCP",
    "CPX","SBC","NOP","ISC","CPX","SBC","INC","ISC","INX","SBC","NOP","SBC","CPX","SBC","INC","ISC",
    "BEQ","SBC","HLT","ISC","NOP","SBC","INC","ISC","SED","SBC","NOP","ISC","NOP","SBC","INC","ISC",
};

void reset(const char* rom_path) {
    load_rom(rom_path);

    u8 pcl = read_mem(0xFFFC);
    u8 pch = read_mem(0xFFFD);
    cpu.pc = (u16)((pch << 8) | pcl);
    cpu.sp = 0xFD;
    cpu.flags.interrupt_disable = true;
}

void push(u8 value) {
    write_mem((u16)(0x100 + cpu.sp), value);
    cpu.sp--;
}

u8 pull(void) {
    cpu.sp++;
    u8 temp = read_mem((u16)(0x100 + cpu.sp));
    return temp;
}

void read_absolute_addressed(void) {
    cpu.address_bus = read_mem(cpu.pc);
    cpu.pc++;
    cpu.address_bus = (u16)((read_mem(cpu.pc) << 8) | cpu.address_bus);
    cpu.pc++;
}

void read_zeropage_addressed(void) {
    cpu.address_bus = read_mem(cpu.pc);
    cpu.pc++;
}

void read_zeropage_addressed_x(void) {
    u8 temp = read_mem(cpu.pc);
    cpu.pc++;
    cpu.address_bus = (temp + cpu.x) & 0xFF;
}

void read_zeropage_addressed_y(void) {
    u8 temp = read_mem(cpu.pc);
    cpu.pc++;
    cpu.address_bus = (temp + cpu.y) & 0xFF;
}

void read_absolute_addressed_x(void) {
    u8 low = read_mem(cpu.pc);
    cpu.pc++;
    u8 high = read_mem(cpu.pc);
    cpu.pc++;
    cpu.address_bus = (u16)((high << 8) | low);
    cpu.address_bus = (u16)(cpu.address_bus + cpu.x);
}

void read_absolute_addressed_y(void) {
    u8 low = read_mem(cpu.pc);
    cpu.pc++;
    u8 high = read_mem(cpu.pc);
    cpu.pc++;
    cpu.address_bus = (u16)((high << 8) | low);
    cpu.address_bus = (u16)(cpu.address_bus + cpu.y);
}

void read_indirect_x(void) {
    cpu.address_bus = (read_mem(cpu.pc) + cpu.x) & 0xFF;
    cpu.pc++;
    cpu.address_bus = (u16)(((read_mem(cpu.address_bus + 1) << 8) & 0xFF00) | (read_mem(cpu.address_bus) & 0xFF));
}

void read_indirect_y(void) {
    cpu.address_bus = (read_mem(cpu.pc)) & 0xFF;
    cpu.pc++;
    cpu.address_bus = (u16)(((read_mem(cpu.address_bus + 1) << 8) & 0xFF00) | (read_mem(cpu.address_bus) & 0xFF));
    cpu.address_bus += cpu.y;
}

void bitwise_and(u8 value) {
    cpu.a &= value;
    cpu.flags.zero = cpu.a == 0;
    cpu.flags.negative = (cpu.a & 0x80) != 0;
}

void bitwise_ora(u8 value) {
    cpu.a |= value;
    cpu.flags.zero = cpu.a == 0;
    cpu.flags.negative = (cpu.a & 0x80) != 0;
}

u8 opcode_asl(u8 value) {
    cpu.flags.carry = value & 0x80;
    value <<= 1;
    cpu.flags.zero = value == 0;
    cpu.flags.negative = (value & 0x80) != 0;
    return value;
}

u8 opcode_lsr(u8 value) {
    cpu.flags.carry = value & 0x01;
    value >>= 1;
    cpu.flags.zero = value == 0;
    cpu.flags.negative = 0;
    return value;
}

u8 opcode_rol(u8 value) {
    bool yes = cpu.flags.carry;
    cpu.flags.carry = value & 0x80;
    value <<= 1;
    if (yes) value |= 1;
    cpu.flags.zero = value == 0;
    cpu.flags.negative = (value & 0x80) != 0;
    return value;
}

u8 opcode_ror(u8 value) {
    bool yes = cpu.flags.carry;
    cpu.flags.carry = value & 0x01;
    value >>= 1;
    if (yes) value |= 0x80;
    cpu.flags.zero = value == 0;
    cpu.flags.negative = (value & 0x80) != 0;
    return value;
}

u8 opcode_inc(u8 value) {
    value++;
    cpu.flags.zero = value == 0;
    cpu.flags.negative = (value & 0x80) != 0;
    return value;
}

u8 opcode_dec(u8 value) {
    value--;
    cpu.flags.zero = value == 0;
    cpu.flags.negative = (value & 0x80) != 0;
    return value;
}

u8 opcode_eor(u8 value, u8 value2) {
    value ^= value2;
    cpu.flags.zero = value == 0;
    cpu.flags.negative = (value & 0x80) != 0;
    return value;
}

void opcode_adc(u8 value2) {
    int sum = cpu.a + value2 + (cpu.flags.carry & 0x01);
    cpu.flags.overflow = (~(cpu.a ^ value2) & (cpu.a ^ sum) & 0x80) != 0;
    cpu.flags.carry = sum > 0xFF;
    cpu.a = (u8)sum & 0xFF;
    cpu.flags.negative = (cpu.a & 0x80) != 0;
    cpu.flags.zero = cpu.a == 0;
}

void opcode_sbc(u8 value2) {
    int sum = cpu.a - value2 - (cpu.flags.carry ? 0 : 1);
    cpu.flags.overflow = ((cpu.a ^ value2) & (cpu.a ^ sum) & 0x80) != 0;
    cpu.flags.carry = sum >= 0;
    cpu.a = (u8)sum;
    cpu.flags.negative = (cpu.a & 0x80) != 0;
    cpu.flags.zero = cpu.a == 0;
}

void opcode_cmp(u8 value) {
    cpu.flags.carry = cpu.a >= value;
    cpu.flags.zero  = cpu.a == value;
    cpu.flags.negative = (u8)((cpu.a - value) & 0x80) != 0;
}

void opcode_cpy(u8 value) {
    cpu.flags.carry = cpu.y >= value;
    cpu.flags.zero  = cpu.y == value;
    cpu.flags.negative = (u8)((cpu.y - value) & 0x80) != 0;
}

void opcode_cpx(u8 value) {
    cpu.flags.carry = cpu.x >= value;
    cpu.flags.zero  = cpu.x == value;
    cpu.flags.negative = (u8)((cpu.x - value) & 0x80) != 0;
}

void opcode_bit(u8 value) {
    cpu.flags.zero = (cpu.a & value) == 0;
    cpu.flags.negative = (value & 0x80) != 0;
    cpu.flags.overflow = (value & 0x40) != 0;
}

int emulate_cpu(void) {
    bool previous = ppu.nmi_level;
    ppu.nmi_level = ppu.enable_nmi && ppu.is_vblank;
    if (!previous && ppu.nmi_level) {
        cpu.do_nmi = true;
    }

    u8 opcode;
    if (!cpu.do_nmi) {
        opcode = read_mem(cpu.pc);
        trace(cpu, opcode);
        cpu.pc++;
    } else {
        opcode = 0;
    }

    u8 cycles;
    u8 temp, temp_h, temp_l;
    u16 addr;
    (void)addr;



    /* TODO: adding 1 cycle to stuff that cross page boundaries!!! */
    /* LIST OF opcodes
     *
     * ADC [x]
     * AND [x]
     * ASL [x]
     * BCC [x]
     * BCS [x]
     * BEQ [x]
     * BIT [x]
     * BMI [x]
     * BNE [x]
     * BPL [x]
     * BRK [x]
     * BVC [x]
     * BVS [x]
     * CLC [x]
     * CLD [x]
     * CLI [x]
     * CLV [x]
     * CMP [x]
     * CPX [x]
     * CPY [x]
     * DEC [x]
     * DEX [x]
     * DEY [x]
     * EOR [x]
     * INC [x]
     * INX [x]
     * INY [x]
     * JMP [x]
     * JSR [x]
     * LDA [x]
     * LDX [x]
     * LDY [x]
     * LSR [x]
     * NOP [x]
     * ORA [x]
     * PHA [x]
     * PHP [x]
     * PLA [x]
     * PLP [x]
     * ROL [x]
     * ROR [x]
     * RTI [x]
     * RTS [x]
     * SBC [x]
     * SEC [x]
     * SED [x]
     * SEI [x]
     * STA [x]
     * STX [x]
     * STY [x]
     * TAX [x]
     * TAY [x]
     * TSX [x]
     * TXA [x]
     * TXS [x]
     * TYA [x]
     */

    switch (opcode) {
        case 0x02: // HLT
            cpu.is_halted = true;
            printf("halted\n");
            cycles = 0;
            break;

        /* start branch instructions */
        case 0x10: // BPL (branch on plus)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            if (!cpu.flags.negative) {
                cpu.pc = (u16)(cpu.pc + (i8)temp);
                cycles = 3;
            } else {
                cycles = 2;
            }
            break;
        case 0x30: // BMI (branch on minus)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            if (cpu.flags.negative) {
                cpu.pc = (u16)(cpu.pc + (i8)temp);
                cycles = 3;
            } else {
                cycles = 2;
            }
            break;
        case 0x50: // BVC (branch on overflow cleared)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            if (!cpu.flags.overflow) {
                cpu.pc = (u16)(cpu.pc + (i8)temp);
                cycles = 3;
            } else {
                cycles = 2;
            }
            break;
        case 0x70: // BVS (branch on overflow set)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            if (cpu.flags.overflow) {
                cpu.pc = (u16)(cpu.pc + (i8)temp);
                cycles = 3;
            } else {
                cycles = 2;
            }
            break;
        case 0x90: // BCC (branch on carry clear)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            if (!cpu.flags.carry) {
                cpu.pc = (u16)(cpu.pc + (i8)temp);
                cycles = 3;
            } else {
                cycles = 2;
            }
            break;
        case 0xB0: // BCS (branch on carry set)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            if (cpu.flags.carry) {
                cpu.pc = (u16)(cpu.pc + (i8)temp);
                cycles = 3;
            } else {
                cycles = 2;
            }
            break;
        case 0xD0: // BNE (branch if not equal)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            if (!cpu.flags.zero) {
                cpu.pc = (u16)(cpu.pc + (i8)temp);
                cycles = 3;
            } else {
                cycles = 2;
            }
            break;
        case 0xF0: // BEQ (branch if equal)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            if (cpu.flags.zero) {
                cpu.pc = (u16)(cpu.pc + (i8)temp);
                cycles = 3;
            } else {
                cycles = 2;
            }
            break;
        /* end branch instructions */

        /* start stack ops */
        case 0x20: // JSR (jump to subroutine)
            read_absolute_addressed();
            u16 ret = cpu.pc - 1;
            push((u8)(ret >> 8));
            push((u8)(ret & 0xFF));
            cpu.pc = cpu.address_bus;
            cycles = 6;
            break;

        case 0x48: // PHA (push a)
            push(cpu.a);
            cycles = 3;
            break;

        case 0x60: // RTS (return from subroutine)
            temp_l = pull();
            temp_h = pull();
            cpu.pc = (u16)((temp_h << 8) | temp_l);
            cpu.pc++;
            cycles = 6;
            break;

        case 0x68: // PLA (pull a)
            cpu.a = pull();
            cpu.flags.zero = cpu.a == 0;
            cpu.flags.negative = (cpu.a & 0x80) != 0;
            cycles = 4;
            break;
        /* end stack ops */

        /* start store ops */
        case 0x81: // STA indirect,x
            read_indirect_x();
            write_mem(cpu.address_bus, cpu.a);
            cycles = 6;
            break;
        case 0x84: // STY zero page
            read_zeropage_addressed();
            write_mem(cpu.address_bus, cpu.y);
            cycles = 3;
            break;
        case 0x85: // STA zero page
            read_zeropage_addressed();
            write_mem(cpu.address_bus, cpu.a);
            cycles = 3;
            break;
        case 0x86: // STX zero page
            read_zeropage_addressed();
            write_mem(cpu.address_bus, cpu.x);
            cycles = 3;
            break;
        case 0x8C: // STY absolute
            read_absolute_addressed();
            write_mem(cpu.address_bus, cpu.y);
            cycles = 4;
            break;
        case 0x8D: // STA absolute
            read_absolute_addressed();
            write_mem(cpu.address_bus, cpu.a);
            cycles = 4;
            break;
        case 0x8E: // STX absolute
            read_absolute_addressed();
            write_mem(cpu.address_bus, cpu.x);
            cycles = 4;
            break;
        case 0x91: // STA indirect,y
            read_indirect_y();
            write_mem(cpu.address_bus, cpu.a);
            cycles = 6;
            break;
        case 0x94: // STY zero page,x
            read_zeropage_addressed_x();
            write_mem(cpu.address_bus, cpu.y);
            cycles = 4;
            break;
        case 0x95: // STA zero page,x
            read_zeropage_addressed_x();
            write_mem(cpu.address_bus, cpu.a);
            cycles = 4;
            break;
        case 0x96: // STX zero page,y
            read_zeropage_addressed_y();
            write_mem(cpu.address_bus, cpu.x);
            cycles = 4;
            break;
        case 0x99: // STA absolute,y
            read_absolute_addressed_y();
            write_mem(cpu.address_bus, cpu.a);
            cycles = 5;
            break;
        case 0x9D: // STA absolute,x
            read_absolute_addressed_x();
            write_mem(cpu.address_bus, cpu.a);
            cycles = 5;
            break;
        /* end store ops */

        /* start load ops */
        case 0xA0: // LDY immediate
            cpu.y = read_mem(cpu.pc);
            cpu.pc++;
            cpu.flags.zero = cpu.y == 0;
            cpu.flags.negative = cpu.y & 0x80;
            cycles = 2;
            break;
        case 0xA1: // LDA indirect,x
            read_indirect_x();
            cpu.a = read_mem(cpu.address_bus);
            cpu.flags.zero = cpu.a == 0;
            cpu.flags.negative = (cpu.a & 0x80) != 0;
            cycles = 6;
            break;
        case 0xA2: // LDX immediate
            cpu.x = read_mem(cpu.pc);
            cpu.pc++;
            cpu.flags.zero = cpu.x == 0;
            cpu.flags.negative = cpu.x & 0x80;
            cycles = 2;
            break;
        case 0xA4: // LDY zero page
            read_zeropage_addressed();
            cpu.y = read_mem(cpu.address_bus);
            cpu.flags.zero = cpu.y == 0;
            cpu.flags.negative = cpu.y & 0x80;
            cycles = 3;
            break;
        case 0xA5: // LDA zero page
            read_zeropage_addressed();
            cpu.a = read_mem(cpu.address_bus);
            cpu.flags.zero = cpu.a == 0;
            cpu.flags.negative = (cpu.a & 0x80) != 0;
            cycles = 3;
            break;
        case 0xA6: // LDX zero page
            read_zeropage_addressed();
            cpu.x = read_mem(cpu.address_bus);
            cpu.flags.zero = cpu.x == 0;
            cpu.flags.negative = cpu.x & 0x80;
            cycles = 3;
            break;
        case 0xA9: // LDA immediate
            cpu.a = read_mem(cpu.pc);
            cpu.pc++;
            cpu.flags.zero = cpu.a == 0;
            cpu.flags.negative = (cpu.a & 0x80) != 0;
            cycles = 2;
            break;
        case 0xAC: // LDY absolute
            read_absolute_addressed();
            cpu.y = read_mem(cpu.address_bus);
            cpu.flags.zero = cpu.y == 0;
            cpu.flags.negative = cpu.y & 0x80;
            cycles = 4;
            break;
        case 0xAD: // LDA absolute
            read_absolute_addressed();
            cpu.a = read_mem(cpu.address_bus);
            cpu.flags.zero = cpu.a == 0;
            cpu.flags.negative = (cpu.a & 0x80) != 0;
            cycles = 4;
            break;
        case 0xAE: // LDX absolute
            read_absolute_addressed();
            cpu.x = read_mem(cpu.address_bus);
            cpu.flags.zero = cpu.x == 0;
            cpu.flags.negative = cpu.x & 0x80;
            cycles = 4;
            break;
        case 0xB1: // LDA indirect,y
            read_indirect_y();
            cpu.a = read_mem(cpu.address_bus);
            cpu.flags.zero = cpu.a == 0;
            cpu.flags.negative = (cpu.a & 0x80) != 0;
            cycles = 5;
            break;
        case 0xB4: // LDY zero page,x
            read_zeropage_addressed_x();
            cpu.y = read_mem(cpu.address_bus);
            cpu.flags.zero = cpu.y == 0;
            cpu.flags.negative = cpu.y & 0x80;
            cycles = 4;
            break;
        case 0xB5: // LDA zero page,x
            read_zeropage_addressed_x();
            cpu.a = read_mem(cpu.address_bus);
            cpu.flags.zero = cpu.a == 0;
            cpu.flags.negative = (cpu.a & 0x80) != 0;
            cycles = 4;
            break;
        case 0xB6: // LDX zero page,y
            read_zeropage_addressed_y();
            cpu.x = read_mem(cpu.address_bus);
            cpu.flags.zero = cpu.x == 0;
            cpu.flags.negative = cpu.x & 0x80;
            cycles = 4;
            break;
        case 0xB9: // LDA absolute,y
            read_absolute_addressed_y();
            cpu.a = read_mem(cpu.address_bus);
            cpu.flags.zero = cpu.a == 0;
            cpu.flags.negative = (cpu.a & 0x80) != 0;
            cycles = 4;
            break;
        case 0xBC: // LDY absolute,x
            read_absolute_addressed_x();
            cpu.y = read_mem(cpu.address_bus);
            cpu.flags.zero = cpu.y == 0;
            cpu.flags.negative = cpu.y & 0x80;
            cycles = 4;
            break;
        case 0xBD: // LDA absolute,x
            read_absolute_addressed_x();
            cpu.a = read_mem(cpu.address_bus);
            cpu.flags.zero = cpu.a == 0;
            cpu.flags.negative = (cpu.a & 0x80) != 0;
            cycles = 4;
            break;
        case 0xBE: // LDX absolute,y
            read_absolute_addressed_y();
            cpu.x = read_mem(cpu.address_bus);
            cpu.flags.zero = cpu.x == 0;
            cpu.flags.negative = cpu.x & 0x80;
            cycles = 4;
            break;
        /* end load ops */

        /* start jumping thingies */ 
        case 0x4C: // JMP (self explanatory)
            read_absolute_addressed();
            cpu.pc = cpu.address_bus;
            cycles = 3;
            break;
        case 0x6C: // JMP (indirect variant) (tf is the difference between indirect indexed and indexed indirect????)
            read_absolute_addressed();
            cpu.pc = (u16)(((read_mem(cpu.address_bus + 1) << 8) & 0xFF00) | (read_mem(cpu.address_bus) & 0xFF));
            cycles = 5;
            break;
        case 0x00: // BRK (break)
            if (!cpu.do_nmi) {
                cpu.pc++;
            }
            push((u8)(cpu.pc >> 8));
            push((u8)cpu.pc);
            push((u8)((cpu.flags.carry << 0) | (cpu.flags.zero << 1) | (cpu.flags.interrupt_disable << 2) | (cpu.flags.decimal << 3) | (cpu.do_nmi ? 0 : (1 << 4)) | (1 << 5) | (cpu.flags.overflow << 6) | (cpu.flags.negative << 7)));
            cpu.pc = (u16)((read_mem((u16)(cpu.do_nmi ? 0xFFFB : 0xFFFF)) << 8) | read_mem((u16)(cpu.do_nmi ? 0xFFFA : 0xFFFE)));
            cpu.do_nmi = false;
            cycles = 7;
            break;
        case 0x40: // RTI (return from interrupt)
            temp = pull();
            cpu.flags.carry             = (temp >> 0) & 1;
            cpu.flags.zero              = (temp >> 1) & 1;
            cpu.flags.interrupt_disable = (temp >> 2) & 1;
            cpu.flags.decimal           = (temp >> 3) & 1;
            cpu.flags.overflow          = (temp >> 6) & 1;
            cpu.flags.negative          = (temp >> 7) & 1;
            temp_l = pull();
            temp_h = pull();
            cpu.pc = (u16)((temp_h << 8) | temp_l);
            cycles = 6;
            break;
        /* end jumping thingies */

        /* start math stuff */
        case 0x88: // DEY (decrement y)
            cpu.y--;
            cpu.flags.zero = cpu.y == 0;
            cpu.flags.negative = cpu.y & 0x80;
            cycles = 2;
            break;
        case 0xCA: // DEX (decrement x)
            cpu.x--;
            cpu.flags.zero = cpu.x == 0;
            cpu.flags.negative = cpu.x & 0x80;
            cycles = 2;
            break;
        case 0xC8: // INY (increment y)
            cpu.y++;
            cpu.flags.zero = cpu.y == 0;
            cpu.flags.negative = cpu.y & 0x80;
            cycles = 2;
            break;
        case 0xE8: // INX (increment x)
            cpu.x++;
            cpu.flags.zero = cpu.x == 0;
            cpu.flags.negative = cpu.x & 0x80;
            cycles = 2;
            break;

        // ASL
        case 0x06: // ASL (zero page variant) (arithmetic shift left)
            read_zeropage_addressed();
            write_mem(cpu.address_bus, opcode_asl(read_mem(cpu.address_bus)));
            cycles = 5;
            break;
        case 0x0A: // ASL (immediate variant) (arithmetic shift left)
            cpu.a = opcode_asl(cpu.a);
            cycles = 2;
            break;
        case 0x0E: // ASL (absolute variant) (arithmetic shift left)
            read_absolute_addressed();
            write_mem(cpu.address_bus, opcode_asl(read_mem(cpu.address_bus)));
            cycles = 6;
            break;
        case 0x16: // ASL (zero page,x variant) (arithmetic shift left)
            read_zeropage_addressed_x();
            write_mem(cpu.address_bus, opcode_asl(read_mem(cpu.address_bus)));
            cycles = 6;
            break;
        case 0x1E: // ASL (absolute,x variant) (arithmetic shift left)
            read_absolute_addressed_x();
            write_mem(cpu.address_bus, opcode_asl(read_mem(cpu.address_bus)));
            cycles = 7;
            break;

        // ROL
        case 0x26: // ROL (zero page variant) (rotate left)
            read_zeropage_addressed();
            write_mem(cpu.address_bus, opcode_rol(read_mem(cpu.address_bus)));
            cycles = 5;
            break;
        case 0x2A: // ROL (a variant) (rotate left)
            cpu.a = opcode_rol(cpu.a);
            cycles = 2;
            break;
        case 0x2E: // ROL (absolute variant) (rotate left)
            read_absolute_addressed();
            write_mem(cpu.address_bus, opcode_rol(read_mem(cpu.address_bus)));
            cycles = 6;
            break;
        case 0x36: // ROL (zero page,x variant) (rotate left)
            read_zeropage_addressed_x();
            write_mem(cpu.address_bus, opcode_rol(read_mem(cpu.address_bus)));
            cycles = 6;
            break;
        case 0x3E: // ROL (absolute,x variant) (rotate left)
            read_absolute_addressed_x();
            write_mem(cpu.address_bus, opcode_rol(read_mem(cpu.address_bus)));
            cycles = 7;
            break;

        // LSR
        case 0x4A: // LSR (a variant) (logical shift right)
            cpu.a = opcode_lsr(cpu.a);
            cycles = 2;
            break;
        case 0x46: // LSR (zero page variant) (logical shift right)
            read_zeropage_addressed();
            write_mem(cpu.address_bus, opcode_lsr(read_mem(cpu.address_bus)));
            cycles = 5;
            break;
        case 0x4E: // LSR (absolute variant) (logical shift right)
            read_absolute_addressed();
            write_mem(cpu.address_bus, opcode_lsr(read_mem(cpu.address_bus)));
            cycles = 6;
            break;
        case 0x56: // LSR (zero page,x variant) (logical shift right)
            read_zeropage_addressed_x();
            write_mem(cpu.address_bus, opcode_lsr(read_mem(cpu.address_bus)));
            cycles = 5;
            break;
        case 0x5E: // LSR (absolute,x variant) (logical shift right)
            read_absolute_addressed_x();
            write_mem(cpu.address_bus, opcode_lsr(read_mem(cpu.address_bus)));
            cycles = 6;
            break;

        // ROR
        case 0x6A: // ROR (a variant) (rotate right)
            cpu.a = opcode_ror(cpu.a);
            cycles = 2;
            break;
        case 0x66: // ROR (zero page variant) (rotate right)
            read_zeropage_addressed();
            write_mem(cpu.address_bus, opcode_ror(read_mem(cpu.address_bus)));
            cycles = 5;
            break;
        case 0x6E: // ROR (absolute variant) (rotate right)
            read_absolute_addressed();
            write_mem(cpu.address_bus, opcode_ror(read_mem(cpu.address_bus)));
            cycles = 6;
            break;
        case 0x76: // ROR (zero page,x variant) (rotate right)
            read_zeropage_addressed_x();
            write_mem(cpu.address_bus, opcode_ror(read_mem(cpu.address_bus)));
            cycles = 6;
            break;
        case 0x7E: // ROR (absolute,x variant) (rotate right)
            read_absolute_addressed_x();
            write_mem(cpu.address_bus, opcode_ror(read_mem(cpu.address_bus)));
            cycles = 7;
            break;

        // INC
        case 0xE6: // INC (zero page variant) (increment memory)
            read_zeropage_addressed();
            write_mem(cpu.address_bus, opcode_inc(read_mem(cpu.address_bus)));
            cycles = 5;
            break;
        case 0xEE: // INC (absolute variant) (increment memory)
            read_absolute_addressed();
            write_mem(cpu.address_bus, opcode_inc(read_mem(cpu.address_bus)));
            cycles = 6;
            break;
        case 0xF6: // INC (zero page,x variant) (increment memory)
            read_zeropage_addressed_x();
            write_mem(cpu.address_bus, opcode_inc(read_mem(cpu.address_bus)));
            cycles = 6;
            break;
        case 0xFE: // INC (absolute,x variant) (increment memory)
            read_absolute_addressed_x();
            write_mem(cpu.address_bus, opcode_inc(read_mem(cpu.address_bus)));
            cycles = 7;
            break;
        // DEC
        case 0xC6: // DEC (zero page variant) (decrement memory)
            read_zeropage_addressed();
            write_mem(cpu.address_bus, opcode_dec(read_mem(cpu.address_bus)));
            cycles = 5;
            break;
        case 0xCE: // DEC (absolute variant) (decrement memory)
            read_absolute_addressed();
            write_mem(cpu.address_bus, opcode_dec(read_mem(cpu.address_bus)));
            cycles = 6;
            break;
        case 0xD6: // DEC (zero page,x variant) (decrement memory)
            read_zeropage_addressed_x();
            write_mem(cpu.address_bus, opcode_dec(read_mem(cpu.address_bus)));
            cycles = 6;
            break;
        case 0xDE: // DEC (absolute,x variant) (decrement memory)
            read_absolute_addressed_x();
            write_mem(cpu.address_bus, opcode_dec(read_mem(cpu.address_bus)));
            cycles = 7;
            break;

        // ADC
        case 0x61: // ADC (indirect,x variant) (add with carry)
            read_indirect_x();
            opcode_adc(read_mem(cpu.address_bus));
            cycles = 6;
            break;
        case 0x65: // ADC (zero page variant) (add with carry)
            read_zeropage_addressed();
            opcode_adc(read_mem(cpu.address_bus));
            cycles = 3;
            break;
        case 0x69: // ADC (immediate variant) (add with carry)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            opcode_adc(temp);
            cycles = 2;
            break;
        case 0x6D: // ADC (absolute variant) (add with carry)
            read_absolute_addressed();
            opcode_adc(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0x71: // ADC (indirect,y variant) (add with carry)
            read_indirect_y();
            opcode_adc(read_mem(cpu.address_bus));
            cycles = 5;
            break;
        case 0x75: // ADC (zero page,x variant) (add with carry)
            read_zeropage_addressed_x();
            opcode_adc(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0x79: // ADC (absolute,y variant) (add with carry)
            read_absolute_addressed_y();
            opcode_adc(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0x7D: // ADC (absolute,x variant) (add with carry)
            read_absolute_addressed_x();
            opcode_adc(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        // SBC
        case 0xE1: // SBC (indirect,x variant) (subtract with carry)
            read_indirect_x();
            opcode_sbc(read_mem(cpu.address_bus));
            cycles = 6;
            break;
        case 0xE5: // SBC (zero page variant) (subtract with carry)
            read_zeropage_addressed();
            opcode_sbc(read_mem(cpu.address_bus));
            cycles = 3;
            break;
        case 0xE9: // SBC (immediate variant) (subtract with carry)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            opcode_sbc(temp);
            cycles = 2;
            break;
        case 0xED: // SBC (absolute variant) (subtract with carry)
            read_absolute_addressed();
            opcode_sbc(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0xF1: // SBC (indirect,y variant) (subtract with carry)
            read_indirect_y();
            opcode_sbc(read_mem(cpu.address_bus));
            cycles = 5;
            break;
        case 0xF5: // SBC (zero page,x variant) (subtract with carry)
            read_zeropage_addressed_x();
            opcode_sbc(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0xF9: // SBC (absolute,y variant) (subtract with carry)
            read_absolute_addressed_y();
            opcode_sbc(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0xFD: // SBC (absolute,x variant) (subtract with carry)
            read_absolute_addressed_x();
            opcode_sbc(read_mem(cpu.address_bus));
            cycles = 4;
            break;

        // CMP (i didn't know what family to put this in)
        case 0xC9: // CMP (immediate variant) (compare accumulator)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            opcode_cmp(temp);
            cycles = 2;
            break;
        case 0xC5: // CMP (zero page variant) (compare accumulator)
            read_zeropage_addressed();
            opcode_cmp(read_mem(cpu.address_bus));
            cycles = 3;
            break;
        case 0xCD: // CMP (absolute variant) (compare accumulator)
            read_absolute_addressed();
            opcode_cmp(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0xD5: // CMP (zero page,x variant) (compare accumulator)
            read_zeropage_addressed_x();
            opcode_cmp(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0xD9: // CMP (absolute,y variant) (compare accumulator)
            read_absolute_addressed_y();
            opcode_cmp(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0xDD: // CMP (absolute,x variant) (compare accumulator)
            read_absolute_addressed_x();
            opcode_cmp(read_mem(cpu.address_bus));
            cycles = 4;
            break;

        // CPX (i didn't know what family to put this in)
        case 0xE0: // CPX (immediate variant) (compare x register)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            opcode_cpx(temp);
            cycles = 2;
            break;
        case 0xE4: // CPX (zero page variant) (compare x register)
            read_zeropage_addressed();
            opcode_cpx(read_mem(cpu.address_bus));
            cycles = 3;
            break;
        case 0xEC: // CPX (absolute variant) (compare x register)
            read_absolute_addressed();
            opcode_cpx(read_mem(cpu.address_bus));
            cycles = 4;
            break;

        // CPY (i didn't know what family to put this in)
        case 0xC0: // CPY (immediate variant) (compare y register)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            opcode_cpy(temp);
            cycles = 2;
            break;
        case 0xC4: // CPY (zero page variant) (compare y register)
            read_zeropage_addressed();
            opcode_cpy(read_mem(cpu.address_bus));
            cycles = 3;
            break;
        case 0xCC: // CPY (absolute variant) (compare y register)
            read_absolute_addressed();
            opcode_cpy(read_mem(cpu.address_bus));
            cycles = 4;
            break;

        // BIT
        case 0x24: // BIT (zero page variant) (test bits)
            read_zeropage_addressed();
            opcode_bit(read_mem(cpu.address_bus));
            cycles = 3;
            break;
        case 0x2C: // BIT (absolute variant) (test bits)
            read_absolute_addressed();
            opcode_bit(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        /* end math stuff */

        /* start bitwise ops */
        // SECTION AND
        case 0x21: // AND (indirect,x variant) (and with accumulator)
            read_indirect_x();
            bitwise_and(read_mem(cpu.address_bus));
            cycles = 6;
            break;
        case 0x25: // AND (zero page variant) (and with accumulator)
            read_zeropage_addressed();
            bitwise_and(read_mem((u16)cpu.address_bus));
            cycles = 3;
            break;
        case 0x29: // AND (immediate variant) (and with accumulator)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            bitwise_and(temp);
            cycles = 2;
            break;
        case 0x2D: // AND (absolute variant) (and with accumulator)
            read_absolute_addressed();
            bitwise_and(read_mem(cpu.address_bus));
            cycles = 4; break;
        case 0x31: // AND (indirect,y variant) (and with accumulator)
            read_indirect_y();
            bitwise_and(read_mem(cpu.address_bus));
            cycles = 5;
            break;
        case 0x35: // AND (zero page,x variant) (and with accumulator)
            read_zeropage_addressed_x();
            bitwise_and(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0x39: // AND (absolute,y variant) (and with accumulator)
            read_absolute_addressed_y();
            bitwise_and(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0x3D: // AND (absolute,x variant) (and with accumulator)
            read_absolute_addressed_x();
            bitwise_and(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        // SECTION OR
        case 0x01: // ORA (indirect,x variant) (or with accumulator)
            read_indirect_x();
            bitwise_ora(read_mem(cpu.address_bus));
            cycles = 6;
            break;
        case 0x05: // ORA (zero page variant) (or with accumulator)
            read_zeropage_addressed();
            bitwise_ora(read_mem(cpu.address_bus));
            cycles = 3;
            break;
        case 0x09: // ORA (immediate variant) (or with accumulator)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            bitwise_ora(temp);
            cycles = 2;
            break;
        case 0x0D: // ORA (absolute variant) (or with accumulator)
            read_absolute_addressed();
            bitwise_ora(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0x11: // ORA (indirect,y variant) (or with accumulator)
            read_indirect_y();
            bitwise_ora(read_mem(cpu.address_bus));
            cycles = 5;
            break;
        case 0x15: // ORA (zero page,x variant) (or with accumulator)
            read_zeropage_addressed_x();
            bitwise_ora(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0x19: // ORA (absolute,y variant) (or with accumulator)
            read_absolute_addressed_y();
            bitwise_ora(read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0x1D: // ORA (absolute,x variant) (or with accumulator)
            read_absolute_addressed_x();
            bitwise_ora(read_mem(cpu.address_bus));
            cycles = 4;
            break;

        // EOR (XOR)
        case 0x41: // EOR (indirect,x variant) (exclusive or)
            read_indirect_x();
            cpu.a = opcode_eor(cpu.a, read_mem(cpu.address_bus));
            cycles = 6;
            break;
        case 0x45: // EOR (zero page variant) (exclusive or)
            read_zeropage_addressed();
            cpu.a = opcode_eor(cpu.a, read_mem(cpu.address_bus));
            cycles = 3;
            break;
        case 0x49: // EOR (immediate variant) (exclusive or)
            temp = read_mem(cpu.pc);
            cpu.pc++;
            cpu.a = opcode_eor(cpu.a, temp);
            cycles = 2;
            break;
        case 0x4D: // EOR (absolute variant) (exclusive or)
            read_absolute_addressed();
            cpu.a = opcode_eor(cpu.a, read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0x51: // EOR (indirect,y variant) (exclusive or)
            read_indirect_y();
            cpu.a = opcode_eor(cpu.a, read_mem(cpu.address_bus));
            cycles = 5;
            break;
        case 0x5D: // EOR (absolute,x variant) (exclusive or)
            read_absolute_addressed_x();
            cpu.a = opcode_eor(cpu.a, read_mem(cpu.address_bus));
            cycles = 4;
            break;
        case 0x59: // EOR (absolute,y variant) (exclusive or)
            read_absolute_addressed_y();
            cpu.a = opcode_eor(cpu.a, read_mem(cpu.address_bus));
            cycles = 4;
            break;
        /* end bitwise ops */

        /* start transfers */
        case 0x8A: // TXA (transfer x to a)
            cpu.a = cpu.x;
            cpu.flags.zero = cpu.a == 0;
            cpu.flags.negative = (cpu.a & 0x80) != 0;
            cycles = 2;
            break;
        case 0x98: // TYA (transfer y to a)
            cpu.a = cpu.y;
            cpu.flags.zero = cpu.a == 0;
            cpu.flags.negative = (cpu.a & 0x80) != 0;
            cycles = 2;
            break;
        case 0x9A: // TXS (transfer x to sp)
            cpu.sp = cpu.x;
            cycles = 2;
            break;
        case 0xAA: // TAX (transfer a to x)
            cpu.x = cpu.a;
            cpu.flags.zero = cpu.x == 0;
            cpu.flags.negative = cpu.x & 0x80;
            cycles = 2;
            break;
        case 0xA8: // TAY (transfer a to y)
            cpu.y = cpu.a;
            cpu.flags.zero = cpu.y == 0;
            cpu.flags.negative = cpu.y & 0x80;
            cycles = 2;
            break;
        case 0xBA: // TSX (transfer sp to x)
            cpu.x = cpu.sp;
            cpu.flags.zero = cpu.x == 0;
            cpu.flags.negative = cpu.x & 0x80;
            cycles = 2;
            break;
        /* end transfers */

        /* start flag manip */
        case 0x18: // CLC (clear carry)
            cpu.flags.carry = false;
            cycles = 2;
            break;
        case 0x38: // SEC (set carry)
            cpu.flags.carry = true;
            cycles = 2;
            break;
        case 0x58: // CLI (clear interrupt disable)
            cpu.flags.interrupt_disable = false;
            cycles = 2;
            break;
        case 0x78: // SEI (set interrupt disable)
            cpu.flags.interrupt_disable = true;
            cycles = 2;
            break;
        case 0xB8: // CLV (clear overflow)
            cpu.flags.overflow = false;
            cycles = 2;
            break;
        case 0xD8: // CLD (clear decimal)
            cpu.flags.decimal = false;
            cycles = 2;
            break;
        case 0xF8: // SED (set decimal)
            cpu.flags.decimal = true;
            cycles = 2;
            break;

        // PHP and PLP
        case 0x08: // PHP
            push((u8)((cpu.flags.carry << 0) | (cpu.flags.zero << 1) | (cpu.flags.interrupt_disable << 2) | (cpu.flags.decimal << 3) | (1 << 4) | (1 << 5) | (cpu.flags.overflow << 6) | (cpu.flags.negative << 7)));
            cycles = 3;
            break;
        case 0x28: // PLP
            temp = pull();
            cpu.flags.carry             = (temp >> 0) & 1;
            cpu.flags.zero              = (temp >> 1) & 1;
            cpu.flags.interrupt_disable = (temp >> 2) & 1;
            cpu.flags.decimal           = (temp >> 3) & 1;
            cpu.flags.overflow          = (temp >> 6) & 1;
            cpu.flags.negative          = (temp >> 7) & 1;
            cycles = 3;
            break;
        /* end flag manip */

        /* start of random stuff */
        case 0xEA: // NOP (obviously)
            cycles = 2;
            break;
        /* end of random stuff */

        default: // unknown
            if (logging) printf("invalid op: %02X\n", opcode);
            cycles = 0;
            break;
    }

    int ret = cycles;

    while (cycles > 0) {
        cycles--;
        emulate_ppu();
        emulate_ppu();
        emulate_ppu();
    }

    return ret;
}

void trace(CPU state, u8 opcode) {
    if (logging) {
        printf("$%04X %02X %s A:%02X X:%02X Y:%02X SP:%02X F:%c%c%c--%c%c%c\n",
               state.pc, opcode, opcodes[opcode], state.a, state.x, state.y, state.sp, 
               (state.flags.carry ? 'C' : '.'), (state.flags.zero ? '0' : '.'),
               (state.flags.interrupt_disable ? 'I' : '.'), (state.flags.decimal ? 'D' : '.'),
               (state.flags.overflow ? 'O' : '.'), (state.flags.negative ? 'N' : '.'));
    }
}

void hexdump(Memory memory) {
    for (int y = 0; y < 0x20; y++) {
        for (int x = 0; x < 0x10; x++) {
            printf("%02X ", memory.ram[(y * 0x10) + x]);
        }
        printf("\n");
    }
}
