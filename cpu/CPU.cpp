#include "CPU.h"
#include "../mmu/MMU.h"

//Read the next 8 bits from the program counter (next instruction)
uint8_t CPU::fetch8() {
    return mmu_.read(regs_.pc++);
}

//Read the next 16 bits from the program counter (next instruction including extra instruction data)
uint16_t CPU::fetch16() {
    uint16_t lo = fetch8(); return lo | uint16_t(fetch8()) << 8;
}

uint8_t CPU::readReg(uint8_t idx) {
    switch (idx) {
        case 0: 
            return regs_.b;
        case 1:
            return regs_.c;
        case 2:
            return regs_.d;
        case 3:
            return regs_.e;
        case 4:
            return regs_.h;
        case 5:
            return regs_.l;
        case 6:
            return mmu_.read(regs_.getHl());
        case 7:
            return regs_.a;
    }
    return 0;
}

void CPU::writeReg(uint8_t idx, uint8_t value) {
    switch (idx) {
        case 0:
            regs_.b = value;
            break;
        case 1:
            regs_.c = value;
            break;
        case 2:
            regs_.d = value;
            break;
        case 3:
            regs_.e = value;
            break;
        case 4:
            regs_.h = value;
            break;
        case 5:
            regs_.l = value;
            break;
        case 6:
            mmu_.write(regs_.getHl(), value);
            break;
        case 7:
            regs_.a = value;
            break;
    }
}

//https://gbdev.io/pandocs/Interrupt_Sources.html
int CPU::step() {
    if (imeDelay_ > 0 && --imeDelay_ == 0) {
        ime_ = true;
    }

    uint8_t pending = uint8_t(mmu_.getIf() & mmu_.getIe() & 0b0001'1111);

    if (halted_) {
        if (pending == 0) {
            return 4;
        }
        halted_ = false;
    }

    if (ime_ && pending != 0) {
        ime_ = false;
        imeDelay_ = 0;

        uint8_t bit = 0b0000'0001;
        while ((pending & bit) == 0) {
            bit <<= 1;
        }

        mmu_.setIf(uint8_t(mmu_.getIf() & ~bit));
        push16(regs_.pc);

        switch (bit) {
            case 0b0000'0001:
                regs_.pc = 0x0040;
                break;
            case 0b0000'0010:
                regs_.pc = 0x0048;
                break;
            case 0b0000'0100:
                regs_.pc = 0x0050;
                break;
            case 0b0000'1000:
                regs_.pc = 0x0058;
                break;
            case 0b0001'0000:
                regs_.pc = 0x0060;
                break;
        }
        return 20;
    }

    return execute(fetch8());
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#INC_r8
uint8_t CPU::inc8(uint8_t value) {
    uint8_t result = uint8_t(value + 1);
    regs_.setFlag(Registers::FLAG_Z, result == 0);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H, (value & 0b0000'1111) == 0b0000'1111);
    return result;
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#DEC_r8
uint8_t CPU::dec8(uint8_t value) {
    uint8_t result = uint8_t(value - 1);
    regs_.setFlag(Registers::FLAG_Z, result == 0);
    regs_.setFlag(Registers::FLAG_N, true);
    regs_.setFlag(Registers::FLAG_H, (value & 0b0000'1111) == 0b0000'0000);
    return result;
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#ADD_HL,r16
void CPU::addHL(uint16_t value) {
    uint16_t overflowMask = 0b0000'1111'1111'1111;
    uint16_t hl = regs_.getHl();
    uint32_t sum = uint32_t(hl) + value;

    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H, ((hl & overflowMask) + (value & overflowMask)) > overflowMask);
    regs_.setFlag(Registers::FLAG_C, sum > 0b1111'1111'1111'1111);
    regs_.setHl(uint16_t(sum));
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#LD_HL,SP+e8
uint16_t CPU::spOffset(uint8_t offset) {
    uint8_t low = uint8_t(regs_.sp);
    uint16_t result = uint16_t(regs_.sp + int8_t(offset));

    regs_.setFlag(Registers::FLAG_Z, false);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H, ((low & 0b0000'1111) + (offset & 0b0000'1111)) > 0b0000'1111);
    regs_.setFlag(Registers::FLAG_C, (uint16_t(low) + offset) > 0b1111'1111);
    return result;
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#DAA
void CPU::daa() {
    uint8_t correction = 0;
    bool carry = regs_.checkFlag(Registers::FLAG_C);

    if (regs_.checkFlag(Registers::FLAG_N)) {
        if (regs_.checkFlag(Registers::FLAG_H)) correction |= 0x06;
        if (carry) correction |= 0x60;
        regs_.a = uint8_t(regs_.a - correction);
    } else {
        if (regs_.checkFlag(Registers::FLAG_H) || (regs_.a & 0b0000'1111) > 0b0000'1001) {
            correction |= 0x06;
        }
        if (carry || regs_.a > 0x99) {
            correction |= 0x60;
            carry = true;
        }
        regs_.a = uint8_t(regs_.a + correction);
    }

    regs_.setFlag(Registers::FLAG_Z, regs_.a == 0);
    regs_.setFlag(Registers::FLAG_H, false);
    regs_.setFlag(Registers::FLAG_C, carry);
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#ADD_A,r8
void CPU::addA(uint8_t value) {
    uint8_t a = regs_.a;
    uint16_t result = uint16_t(a) + value;

    regs_.setFlag(Registers::FLAG_Z, uint8_t(result) == 0);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H,
        ((a & 0b0000'1111) + (value & 0b0000'1111)) > 0b0000'1111);
    regs_.setFlag(Registers::FLAG_C, result > 0b1111'1111);
    regs_.a = uint8_t(result);
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#ADC_A,r8
void CPU::adcA(uint8_t value) {
    uint8_t a = regs_.a;
    uint8_t carry = regs_.checkFlag(Registers::FLAG_C) ? 1 : 0;
    uint16_t result = uint16_t(a) + value + carry;

    regs_.setFlag(Registers::FLAG_Z, uint8_t(result) == 0);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H,
        ((a & 0b0000'1111) + (value & 0b0000'1111) + carry) > 0b0000'1111);
    regs_.setFlag(Registers::FLAG_C, result > 0b1111'1111);
    regs_.a = uint8_t(result);
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#SUB_r8
void CPU::subA(uint8_t value) {
    uint8_t a = regs_.a;
    uint8_t result = uint8_t(a - value);

    regs_.setFlag(Registers::FLAG_Z, result == 0);
    regs_.setFlag(Registers::FLAG_N, true);
    regs_.setFlag(Registers::FLAG_H, (a & 0b0000'1111) < (value & 0b0000'1111));
    regs_.setFlag(Registers::FLAG_C, a < value);
    regs_.a = result;
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#SBC_A,r8
void CPU::sbcA(uint8_t value) {
    uint8_t a = regs_.a;
    uint8_t carry = regs_.checkFlag(Registers::FLAG_C) ? 1 : 0;
    uint8_t result = uint8_t(a - value - carry);

    regs_.setFlag(Registers::FLAG_Z, result == 0);
    regs_.setFlag(Registers::FLAG_N, true);
    regs_.setFlag(Registers::FLAG_H,
        (a & 0b0000'1111) < ((value & 0b0000'1111) + carry));
    regs_.setFlag(Registers::FLAG_C, uint16_t(a) < uint16_t(value) + carry);
    regs_.a = result;
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#AND_r8
void CPU::andA(uint8_t value) {
    regs_.a = uint8_t(regs_.a & value);

    regs_.setFlag(Registers::FLAG_Z, regs_.a == 0);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H, true);
    regs_.setFlag(Registers::FLAG_C, false);
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#XOR_r8
void CPU::xorA(uint8_t value) {
    regs_.a = uint8_t(regs_.a ^ value);

    regs_.setFlag(Registers::FLAG_Z, regs_.a == 0);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H, false);
    regs_.setFlag(Registers::FLAG_C, false);
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#OR_r8
void CPU::orA(uint8_t value) {
    regs_.a = uint8_t(regs_.a | value);

    regs_.setFlag(Registers::FLAG_Z, regs_.a == 0);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H, false);
    regs_.setFlag(Registers::FLAG_C, false);
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#CP_r8
void CPU::cpA(uint8_t value) {
    uint8_t a = regs_.a;
    uint8_t result = uint8_t(a - value);

    regs_.setFlag(Registers::FLAG_Z, result == 0);
    regs_.setFlag(Registers::FLAG_N, true);
    regs_.setFlag(Registers::FLAG_H, (a & 0b0000'1111) < (value & 0b0000'1111));
    regs_.setFlag(Registers::FLAG_C, a < value);
}

void CPU::push16(uint16_t value) {
    mmu_.write(--regs_.sp, uint8_t(value >> 8));
    mmu_.write(--regs_.sp, uint8_t(value));
}

uint16_t CPU::pop16() {
    uint8_t lo = mmu_.read(regs_.sp++);
    uint8_t hi = mmu_.read(regs_.sp++);
    return uint16_t(hi) << 8 | lo;
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#RLC_r8
uint8_t CPU::rlc(uint8_t value) {
    uint8_t carry = uint8_t(value >> 7);
    uint8_t result = uint8_t((value << 1) | carry);
    regs_.setFlag(Registers::FLAG_Z, result == 0);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H, false);
    regs_.setFlag(Registers::FLAG_C, carry != 0);
    return result;
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#RRC_r8
uint8_t CPU::rrc(uint8_t value) {
    uint8_t carry = uint8_t(value & 0b0000'0001);
    uint8_t result = uint8_t((value >> 1) | (value << 7));
    regs_.setFlag(Registers::FLAG_Z, result == 0);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H, false);
    regs_.setFlag(Registers::FLAG_C, carry != 0);
    return result;
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#RL_r8
uint8_t CPU::rl(uint8_t value) {
    uint8_t carry = uint8_t(value >> 7);
    uint8_t oldC = regs_.checkFlag(Registers::FLAG_C) ? 1 : 0;
    uint8_t result = uint8_t((value << 1) | oldC);
    regs_.setFlag(Registers::FLAG_Z, result == 0);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H, false);
    regs_.setFlag(Registers::FLAG_C, carry != 0);
    return result;
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#RR_r8
uint8_t CPU::rr(uint8_t value) {
    uint8_t carry = uint8_t(value & 0b0000'0001);
    uint8_t oldC = regs_.checkFlag(Registers::FLAG_C) ? 0b1000'0000 : 0;
    uint8_t result = uint8_t((value >> 1) | oldC);
    regs_.setFlag(Registers::FLAG_Z, result == 0);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H, false);
    regs_.setFlag(Registers::FLAG_C, carry != 0);
    return result;
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#SLA_r8
uint8_t CPU::sla(uint8_t value) {
    uint8_t carry = uint8_t(value >> 7);
    uint8_t result = uint8_t(value << 1);
    regs_.setFlag(Registers::FLAG_Z, result == 0);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H, false);
    regs_.setFlag(Registers::FLAG_C, carry != 0);
    return result;
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#SRA_r8
uint8_t CPU::sra(uint8_t value) {
    uint8_t carry = uint8_t(value & 0b0000'0001);
    uint8_t result = uint8_t((value >> 1) | (value & 0b1000'0000));
    regs_.setFlag(Registers::FLAG_Z, result == 0);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H, false);
    regs_.setFlag(Registers::FLAG_C, carry != 0);
    return result;
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#SWAP_r8
uint8_t CPU::swap(uint8_t value) {
    uint8_t result = uint8_t((value << 4) | (value >> 4));
    regs_.setFlag(Registers::FLAG_Z, result == 0);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H, false);
    regs_.setFlag(Registers::FLAG_C, false);
    return result;
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#SRL_r8
uint8_t CPU::srl(uint8_t value) {
    uint8_t carry = uint8_t(value & 0b0000'0001);
    uint8_t result = uint8_t(value >> 1);
    regs_.setFlag(Registers::FLAG_Z, result == 0);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H, false);
    regs_.setFlag(Registers::FLAG_C, carry != 0);
    return result;
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#RLCA
void CPU::rlca() {
    regs_.a = rlc(regs_.a);
    regs_.setFlag(Registers::FLAG_Z, false);
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#RRCA
void CPU::rrca() {
    regs_.a = rrc(regs_.a);
    regs_.setFlag(Registers::FLAG_Z, false);
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#RLA
void CPU::rla() {
    regs_.a = rl(regs_.a);
    regs_.setFlag(Registers::FLAG_Z, false);
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#RRA
void CPU::rra() {
    regs_.a = rr(regs_.a);
    regs_.setFlag(Registers::FLAG_Z, false);
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#BIT_u3,r8
void CPU::bit(uint8_t bitIndex, uint8_t value) {
    regs_.setFlag(Registers::FLAG_Z, (value & (0b0000'0001u << bitIndex)) == 0);
    regs_.setFlag(Registers::FLAG_N, false);
    regs_.setFlag(Registers::FLAG_H, true);
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#RES_u3,r8
uint8_t CPU::res(uint8_t bitIndex, uint8_t value) {
    return uint8_t(value & ~(0b0000'0001u << bitIndex));
}

//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#SET_u3,r8
uint8_t CPU::set(uint8_t bitIndex, uint8_t value) {
    return uint8_t(value | (0b0000'0001u << bitIndex));
}

//Runs the opcode
//Returns the number of t cycles that the cpu would've taken
//https://gbdev.io/gb-opcodes/optables/
//https://rgbds.gbdev.io/docs/v1.0.4/gbz80.7#DESCRIPTION
int CPU::execute(uint8_t opcode) {
    switch (opcode) {
        case 0x00: //NOP
            return 4;
        case 0x01: //LD BC, n16
            regs_.setBc(fetch16());
            return 12;
        case 0x02: //LD [BC], A 
            mmu_.write(regs_.getBc(), regs_.a);
            return 8;
        case 0x03: //INC BC
            regs_.setBc(uint16_t(regs_.getBc() + 1));
            return 8;
        case 0x04: //INC B
            regs_.b = inc8(regs_.b);
            return 4;
        case 0x05: //DEC B
            regs_.b = dec8(regs_.b);
            return 4;
        case 0x06: //LD B, n8
            regs_.b = fetch8();
            return 8;
        case 0x07: //RLCA
            rlca();
            return 4;
        case 0x08: //LD [a16], SP
        {
            uint16_t addr = fetch16();
            mmu_.write(addr, uint8_t(regs_.sp));
            mmu_.write(uint16_t(addr + 1), uint8_t(regs_.sp >> 8));
            return 20;
        }
        case 0x09: //ADD HL, BC
            addHL(regs_.getBc());
            return 8;
        case 0x0A: //LD A, [BC]
            regs_.a = mmu_.read(regs_.getBc());
            return 8;
        case 0x0B: //DEC BC
            regs_.setBc(uint16_t(regs_.getBc() - 1));
            return 8;
        case 0x0C: //INC C
            regs_.c = inc8(regs_.c);
            return 4;
        case 0x0D: //DEC C
            regs_.c = dec8(regs_.c);
            return 4;
        case 0x0E: //LD C, n8
            regs_.c = fetch8();
            return 8;
        case 0x0F: //RRCA
            rrca();
            return 4;
        case 0x10: //STOP n8
            fetch8(); //The opcode takes 2 bytes. Controller has not been implemented yet so this opcode is a placeholder
            return 4;
        case 0x11: //LD DE, n16
            regs_.setDe(fetch16());
            return 12;
        case 0x12: //LD [DE], A
            mmu_.write(regs_.getDe(), regs_.a);
            return 8;
        case 0x13: //INC DE
            regs_.setDe(uint16_t(regs_.getDe() + 1));
            return 8;
        case 0x14: //INC D
            regs_.d = inc8(regs_.d);
            return 4;
        case 0x15: //DEC D
            regs_.d = dec8(regs_.d);
            return 4;
        case 0x16: //LD D, n8
            regs_.d = fetch8();
            return 8;
        case 0x17: //RLA
            rla();
            return 4;
        case 0x18: //JR e8
        {
            int8_t offset = int8_t(fetch8());
            regs_.pc = uint16_t(regs_.pc + offset);
            return 12;
        }
        case 0x19: //ADD HL, DE
            addHL(regs_.getDe());
            return 8;
        case 0x1A: //LD A, [DE]
            regs_.a = mmu_.read(regs_.getDe());
            return 8;
        case 0x1B: //DEC DE
            regs_.setDe(uint16_t(regs_.getDe() - 1));
            return 8;
        case 0x1C: //INC E
            regs_.e = inc8(regs_.e);
            return 4;
        case 0x1D: //DEC E
            regs_.e = dec8(regs_.e);
            return 4;
        case 0x1E: //LD E, n8
            regs_.e = fetch8();
            return 8;
        case 0x1F: //RRA
            rra();
            return 4;
        case 0x20: //JR NZ, e8
        {
            int8_t offset = int8_t(fetch8());
            if (!regs_.checkFlag(Registers::FLAG_Z)) {
                regs_.pc = uint16_t(regs_.pc + offset);
                return 12;
            }
            return 8;
        }
        case 0x21: //LD HL, n16
            regs_.setHl(fetch16());
            return 12;
        case 0x22: //LD [HL+], A
            mmu_.write(regs_.getHl(), regs_.a);
            regs_.setHl(uint16_t(regs_.getHl() + 1));
            return 8;
        case 0x23: //INC HL
            regs_.setHl(uint16_t(regs_.getHl() + 1));
            return 8;
        case 0x24: //INC H
            regs_.h = inc8(regs_.h);
            return 4;
        case 0x25: //DEC H
            regs_.h = dec8(regs_.h);
            return 4;
        case 0x26: //LD H, n8
            regs_.h = fetch8();
            return 8;
        case 0x27: //DAA
            daa();
            return 4;
        case 0x28: //JR Z, e8
        {
            int8_t offset = int8_t(fetch8());
            if (regs_.checkFlag(Registers::FLAG_Z)) {
                regs_.pc = uint16_t(regs_.pc + offset);
                return 12;
            }
            return 8;
        }
        case 0x29: //ADD HL, HL
            addHL(regs_.getHl());
            return 8;
        case 0x2A: //LD A, [HL+]
            regs_.a = mmu_.read(regs_.getHl());
            regs_.setHl(uint16_t(regs_.getHl() + 1));
            return 8;
        case 0x2B: //DEC HL
            regs_.setHl(uint16_t(regs_.getHl() - 1));
            return 8;
        case 0x2C: //INC L
            regs_.l = inc8(regs_.l);
            return 4;
        case 0x2D: //DEC L
            regs_.l = dec8(regs_.l);
            return 4;
        case 0x2E: //LD L, n8
            regs_.l = fetch8();
            return 8;
        case 0x2F: //CPL
            regs_.a = uint8_t(~regs_.a);
            regs_.setFlag(Registers::FLAG_N, true);
            regs_.setFlag(Registers::FLAG_H, true);
            return 4;
        case 0x30: //JR NC, e8
        {
            int8_t offset = int8_t(fetch8());
            if (!regs_.checkFlag(Registers::FLAG_C)) {
                regs_.pc = uint16_t(regs_.pc + offset);
                return 12;
            }
            return 8;
        }
        case 0x31: //LD SP, n16
            regs_.sp = fetch16();
            return 12;
        case 0x32: //LD [HL-], A
            mmu_.write(regs_.getHl(), regs_.a);
            regs_.setHl(uint16_t(regs_.getHl() - 1));
            return 8;
        case 0x33: //INC SP
            regs_.sp = uint16_t(regs_.sp + 1);
            return 8;
        case 0x34: //INC [HL]
            mmu_.write(regs_.getHl(), inc8(mmu_.read(regs_.getHl())));
            return 12;
        case 0x35: //DEC [HL]
            mmu_.write(regs_.getHl(), dec8(mmu_.read(regs_.getHl())));
            return 12;
        case 0x36: //LD [HL], n8
            mmu_.write(regs_.getHl(), fetch8());
            return 12;
        case 0x37: //SCF
            regs_.setFlag(Registers::FLAG_N, false);
            regs_.setFlag(Registers::FLAG_H, false);
            regs_.setFlag(Registers::FLAG_C, true);
            return 4;
        case 0x38: //JR C, e8
        {
            int8_t offset = int8_t(fetch8());
            if (regs_.checkFlag(Registers::FLAG_C)) {
                regs_.pc = uint16_t(regs_.pc + offset);
                return 12;
            }
            return 8;
        }
        case 0x39: //ADD HL, SP
            addHL(regs_.sp);
            return 8;
        case 0x3A: //LD A, [HL-]
            regs_.a = mmu_.read(regs_.getHl());
            regs_.setHl(uint16_t(regs_.getHl() - 1));
            return 8;
        case 0x3B: //DEC SP
            regs_.sp = uint16_t(regs_.sp - 1);
            return 8;
        case 0x3C: //INC A
            regs_.a = inc8(regs_.a);
            return 4;
        case 0x3D: //DEC A
            regs_.a = dec8(regs_.a);
            return 4;
        case 0x3E: //LD A, n8
            regs_.a = fetch8();
            return 8;
        case 0x3F: //CCF
            regs_.setFlag(Registers::FLAG_N, false);
            regs_.setFlag(Registers::FLAG_H, false);
            regs_.setFlag(Registers::FLAG_C, !regs_.checkFlag(Registers::FLAG_C));
            return 4;
        case 0x40: //LD B, B
            regs_.b = regs_.b;
            return 4;
        case 0x41: //LD B, C
            regs_.b = regs_.c;
            return 4;
        case 0x42: //LD B, D
            regs_.b = regs_.d;
            return 4;
        case 0x43: //LD B, E
            regs_.b = regs_.e;
            return 4;
        case 0x44: //LD B, H
            regs_.b = regs_.h;
            return 4;
        case 0x45: //LD B, L
            regs_.b = regs_.l;
            return 4;
        case 0x46: //LD B, [HL]
            regs_.b = mmu_.read(regs_.getHl());
            return 8;
        case 0x47: //LD B, A
            regs_.b = regs_.a;
            return 4;
        case 0x48: //LD C, B
            regs_.c = regs_.b;
            return 4;
        case 0x49: //LD C, C
            regs_.c = regs_.c;
            return 4;
        case 0x4A: //LD C, D
            regs_.c = regs_.d;
            return 4;
        case 0x4B: //LD C, E
            regs_.c = regs_.e;
            return 4;
        case 0x4C: //LD C, H
            regs_.c = regs_.h;
            return 4;
        case 0x4D: //LD C, L
            regs_.c = regs_.l;
            return 4;
        case 0x4E: //LD C, [HL]
            regs_.c = mmu_.read(regs_.getHl());
            return 8;
        case 0x4F: //LD C, A
            regs_.c = regs_.a;
            return 4;
        case 0x50: //LD D, B
            regs_.d = regs_.b;
            return 4;
        case 0x51: //LD D, C
            regs_.d = regs_.c;
            return 4;
        case 0x52: //LD D, D
            regs_.d = regs_.d;
            return 4;
        case 0x53: //LD D, E
            regs_.d = regs_.e;
            return 4;
        case 0x54: //LD D, H
            regs_.d = regs_.h;
            return 4;
        case 0x55: //LD D, L
            regs_.d = regs_.l;
            return 4;
        case 0x56: //LD D, [HL]
            regs_.d = mmu_.read(regs_.getHl());
            return 8;
        case 0x57: //LD D, A
            regs_.d = regs_.a;
            return 4;
        case 0x58: //LD E, B
            regs_.e = regs_.b;
            return 4;
        case 0x59: //LD E, C
            regs_.e = regs_.c;
            return 4;
        case 0x5A: //LD E, D
            regs_.e = regs_.d;
            return 4;
        case 0x5B: //LD E, E
            regs_.e = regs_.e;
            return 4;
        case 0x5C: //LD E, H
            regs_.e = regs_.h;
            return 4;
        case 0x5D: //LD E, L
            regs_.e = regs_.l;
            return 4;
        case 0x5E: //LD E, [HL]
            regs_.e = mmu_.read(regs_.getHl());
            return 8;
        case 0x5F: //LD E, A
            regs_.e = regs_.a;
            return 4;
        case 0x60: //LD H, B
            regs_.h = regs_.b;
            return 4;
        case 0x61: //LD H, C
            regs_.h = regs_.c;
            return 4;
        case 0x62: //LD H, D
            regs_.h = regs_.d;
            return 4;
        case 0x63: //LD H, E
            regs_.h = regs_.e;
            return 4;
        case 0x64: //LD H, H
            regs_.h = regs_.h;
            return 4;
        case 0x65: //LD H, L
            regs_.h = regs_.l;
            return 4;
        case 0x66: //LD H, [HL]
            regs_.h = mmu_.read(regs_.getHl());
            return 8;
        case 0x67: //LD H, A
            regs_.h = regs_.a;
            return 4;
        case 0x68: //LD L, B
            regs_.l = regs_.b;
            return 4;
        case 0x69: //LD L, C
            regs_.l = regs_.c;
            return 4;
        case 0x6A: //LD L, D
            regs_.l = regs_.d;
            return 4;
        case 0x6B: //LD L, E
            regs_.l = regs_.e;
            return 4;
        case 0x6C: //LD L, H
            regs_.l = regs_.h;
            return 4;
        case 0x6D: //LD L, L
            regs_.l = regs_.l;
            return 4;
        case 0x6E: //LD L, [HL]
            regs_.l = mmu_.read(regs_.getHl());
            return 8;
        case 0x6F: //LD L, A
            regs_.l = regs_.a;
            return 4;
        case 0x70: //LD [HL], B
            mmu_.write(regs_.getHl(), regs_.b);
            return 8;
        case 0x71: //LD [HL], C
            mmu_.write(regs_.getHl(), regs_.c);
            return 8;
        case 0x72: //LD [HL], D
            mmu_.write(regs_.getHl(), regs_.d);
            return 8;
        case 0x73: //LD [HL], E
            mmu_.write(regs_.getHl(), regs_.e);
            return 8;
        case 0x74: //LD [HL], H
            mmu_.write(regs_.getHl(), regs_.h);
            return 8;
        case 0x75: //LD [HL], L
            mmu_.write(regs_.getHl(), regs_.l);
            return 8;
        case 0x76: //HALT
            halted_ = true;
            return 4;
        case 0x77: //LD [HL], A
            mmu_.write(regs_.getHl(), regs_.a);
            return 8;
        case 0x78: //LD A, B
            regs_.a = regs_.b;
            return 4;
        case 0x79: //LD A, C
            regs_.a = regs_.c;
            return 4;
        case 0x7A: //LD A, D
            regs_.a = regs_.d;
            return 4;
        case 0x7B: //LD A, E
            regs_.a = regs_.e;
            return 4;
        case 0x7C: //LD A, H
            regs_.a = regs_.h;
            return 4;
        case 0x7D: //LD A, L
            regs_.a = regs_.l;
            return 4;
        case 0x7E: //LD A, [HL]
            regs_.a = mmu_.read(regs_.getHl());
            return 8;
        case 0x7F: //LD A, A
            regs_.a = regs_.a;
            return 4;
        case 0x80: //ADD A, B
            addA(regs_.b);
            return 4;
        case 0x81: //ADD A, C
            addA(regs_.c);
            return 4;
        case 0x82: //ADD A, D
            addA(regs_.d);
            return 4;
        case 0x83: //ADD A, E
            addA(regs_.e);
            return 4;
        case 0x84: //ADD A, H
            addA(regs_.h);
            return 4;
        case 0x85: //ADD A, L
            addA(regs_.l);
            return 4;
        case 0x86: //ADD A, [HL]
            addA(mmu_.read(regs_.getHl()));
            return 8;
        case 0x87: //ADD A, A
            addA(regs_.a);
            return 4;
        case 0x88: //ADC A, B
            adcA(regs_.b);
            return 4;
        case 0x89: //ADC A, C
            adcA(regs_.c);
            return 4;
        case 0x8A: //ADC A, D
            adcA(regs_.d);
            return 4;
        case 0x8B: //ADC A, E
            adcA(regs_.e);
            return 4;
        case 0x8C: //ADC A, H
            adcA(regs_.h);
            return 4;
        case 0x8D: //ADC A, L
            adcA(regs_.l);
            return 4;
        case 0x8E: //ADC A, [HL]
            adcA(mmu_.read(regs_.getHl()));
            return 8;
        case 0x8F: //ADC A, A
            adcA(regs_.a);
            return 4;
        case 0x90: //SUB B
            subA(regs_.b);
            return 4;
        case 0x91: //SUB C
            subA(regs_.c);
            return 4;
        case 0x92: //SUB D
            subA(regs_.d);
            return 4;
        case 0x93: //SUB E
            subA(regs_.e);
            return 4;
        case 0x94: //SUB H
            subA(regs_.h);
            return 4;
        case 0x95: //SUB L
            subA(regs_.l);
            return 4;
        case 0x96: //SUB [HL]
            subA(mmu_.read(regs_.getHl()));
            return 8;
        case 0x97: //SUB A
            subA(regs_.a);
            return 4;
        case 0x98: //SBC A, B
            sbcA(regs_.b);
            return 4;
        case 0x99: //SBC A, C
            sbcA(regs_.c);
            return 4;
        case 0x9A: //SBC A, D
            sbcA(regs_.d);
            return 4;
        case 0x9B: //SBC A, E
            sbcA(regs_.e);
            return 4;
        case 0x9C: //SBC A, H
            sbcA(regs_.h);
            return 4;
        case 0x9D: //SBC A, L
            sbcA(regs_.l);
            return 4;
        case 0x9E: //SBC A, [HL]
            sbcA(mmu_.read(regs_.getHl()));
            return 8;
        case 0x9F: //SBC A, A
            sbcA(regs_.a);
            return 4;
        case 0xA0: //AND B
            andA(regs_.b);
            return 4;
        case 0xA1: //AND C
            andA(regs_.c);
            return 4;
        case 0xA2: //AND D
            andA(regs_.d);
            return 4;
        case 0xA3: //AND E
            andA(regs_.e);
            return 4;
        case 0xA4: //AND H
            andA(regs_.h);
            return 4;
        case 0xA5: //AND L
            andA(regs_.l);
            return 4;
        case 0xA6: //AND [HL]
            andA(mmu_.read(regs_.getHl()));
            return 8;
        case 0xA7: //AND A
            andA(regs_.a);
            return 4;
        case 0xA8: //XOR B
            xorA(regs_.b);
            return 4;
        case 0xA9: //XOR C
            xorA(regs_.c);
            return 4;
        case 0xAA: //XOR D
            xorA(regs_.d);
            return 4;
        case 0xAB: //XOR E
            xorA(regs_.e);
            return 4;
        case 0xAC: //XOR H
            xorA(regs_.h);
            return 4;
        case 0xAD: //XOR L
            xorA(regs_.l);
            return 4;
        case 0xAE: //XOR [HL]
            xorA(mmu_.read(regs_.getHl()));
            return 8;
        case 0xAF: //XOR A
            xorA(regs_.a);
            return 4;
        case 0xB0: //OR B
            orA(regs_.b);
            return 4;
        case 0xB1: //OR C
            orA(regs_.c);
            return 4;
        case 0xB2: //OR D
            orA(regs_.d);
            return 4;
        case 0xB3: //OR E
            orA(regs_.e);
            return 4;
        case 0xB4: //OR H
            orA(regs_.h);
            return 4;
        case 0xB5: //OR L
            orA(regs_.l);
            return 4;
        case 0xB6: //OR [HL]
            orA(mmu_.read(regs_.getHl()));
            return 8;
        case 0xB7: //OR A
            orA(regs_.a);
            return 4;
        case 0xB8: //CP B
            cpA(regs_.b);
            return 4;
        case 0xB9: //CP C
            cpA(regs_.c);
            return 4;
        case 0xBA: //CP D
            cpA(regs_.d);
            return 4;
        case 0xBB: //CP E
            cpA(regs_.e);
            return 4;
        case 0xBC: //CP H
            cpA(regs_.h);
            return 4;
        case 0xBD: //CP L
            cpA(regs_.l);
            return 4;
        case 0xBE: //CP [HL]
            cpA(mmu_.read(regs_.getHl()));
            return 8;
        case 0xBF: //CP A
            cpA(regs_.a);
            return 4;
        case 0xC0: //RET NZ
            if (!regs_.checkFlag(Registers::FLAG_Z)) {
                regs_.pc = pop16();
                return 20;
            }
            return 8;
        case 0xC1: //POP BC
            regs_.setBc(pop16());
            return 12;
        case 0xC2: //JP NZ, a16
        {
            uint16_t addr = fetch16();
            if (!regs_.checkFlag(Registers::FLAG_Z)) {
                regs_.pc = addr;
                return 16;
            }
            return 12;
        }
        case 0xC3: //JP a16
            regs_.pc = fetch16();
            return 16;
        case 0xC4: //CALL NZ, a16
        {
            uint16_t addr = fetch16();
            if (!regs_.checkFlag(Registers::FLAG_Z)) {
                push16(regs_.pc);
                regs_.pc = addr;
                return 24;
            }
            return 12;
        }
        case 0xC5: //PUSH BC
            push16(regs_.getBc());
            return 16;
        case 0xC6: //ADD A, n8
            addA(fetch8());
            return 8;
        case 0xC7: //RST $00
            push16(regs_.pc);
            regs_.pc = 0x0000;
            return 16;
        case 0xC8: //RET Z
            if (regs_.checkFlag(Registers::FLAG_Z)) {
                regs_.pc = pop16();
                return 20;
            }
            return 8;
        case 0xC9: //RET
            regs_.pc = pop16();
            return 16;
        case 0xCA: //JP Z, a16
        {
            uint16_t addr = fetch16();
            if (regs_.checkFlag(Registers::FLAG_Z)) {
                regs_.pc = addr;
                return 16;
            }
            return 12;
        }
        case 0xCB: //CB prefix
            return executeCB(fetch8());
        case 0xCC: //CALL Z, a16
        {
            uint16_t addr = fetch16();
            if (regs_.checkFlag(Registers::FLAG_Z)) {
                push16(regs_.pc);
                regs_.pc = addr;
                return 24;
            }
            return 12;
        }
        case 0xCD: //CALL a16
        {
            uint16_t addr = fetch16();
            push16(regs_.pc);
            regs_.pc = addr;
            return 24;
        }
        case 0xCE: //ADC A, n8
            adcA(fetch8());
            return 8;
        case 0xCF: //RST $08
            push16(regs_.pc);
            regs_.pc = 0x0008;
            return 16;
        case 0xD0: //RET NC
            if (!regs_.checkFlag(Registers::FLAG_C)) {
                regs_.pc = pop16();
                return 20;
            }
            return 8;
        case 0xD1: //POP DE
            regs_.setDe(pop16());
            return 12;
        case 0xD2: //JP NC, a16
        {
            uint16_t addr = fetch16();
            if (!regs_.checkFlag(Registers::FLAG_C)) {
                regs_.pc = addr;
                return 16;
            }
            return 12;
        }
        case 0xD4: //CALL NC, a16
        {
            uint16_t addr = fetch16();
            if (!regs_.checkFlag(Registers::FLAG_C)) {
                push16(regs_.pc);
                regs_.pc = addr;
                return 24;
            }
            return 12;
        }
        case 0xD5: //PUSH DE
            push16(regs_.getDe());
            return 16;
        case 0xD6: //SUB n8
            subA(fetch8());
            return 8;
        case 0xD7: //RST $10
            push16(regs_.pc);
            regs_.pc = 0x0010;
            return 16;
        case 0xD8: //RET C
            if (regs_.checkFlag(Registers::FLAG_C)) {
                regs_.pc = pop16();
                return 20;
            }
            return 8;
        case 0xD9: //RETI
            regs_.pc = pop16();
            ime_ = true;
            imeDelay_ = 0;
            return 16;
        case 0xDA: //JP C, a16
        {
            uint16_t addr = fetch16();
            if (regs_.checkFlag(Registers::FLAG_C)) {
                regs_.pc = addr;
                return 16;
            }
            return 12;
        }
        case 0xDC: //CALL C, a16
        {
            uint16_t addr = fetch16();
            if (regs_.checkFlag(Registers::FLAG_C)) {
                push16(regs_.pc);
                regs_.pc = addr;
                return 24;
            }
            return 12;
        }
        case 0xDE: //SBC A, n8
            sbcA(fetch8());
            return 8;
        case 0xDF: //RST $18
            push16(regs_.pc);
            regs_.pc = 0x0018;
            return 16;
        case 0xE0: //LDH [a8], A
            mmu_.write(uint16_t(0xFF00 + fetch8()), regs_.a);
            return 12;
        case 0xE1: //POP HL
            regs_.setHl(pop16());
            return 12;
        case 0xE2: //LD [C], A
            mmu_.write(uint16_t(0xFF00 + regs_.c), regs_.a);
            return 8;
        case 0xE5: //PUSH HL
            push16(regs_.getHl());
            return 16;
        case 0xE6: //AND n8
            andA(fetch8());
            return 8;
        case 0xE7: //RST $20
            push16(regs_.pc);
            regs_.pc = 0x0020;
            return 16;
        case 0xE8: //ADD SP, r8
            regs_.sp = spOffset(fetch8());
            return 16;
        case 0xE9: //JP [HL]
            regs_.pc = regs_.getHl();
            return 4;
        case 0xEA: //LD [a16], A
            mmu_.write(fetch16(), regs_.a);
            return 16;
        case 0xEE: //XOR n8
            xorA(fetch8());
            return 8;
        case 0xEF: //RST $28
            push16(regs_.pc);
            regs_.pc = 0x0028;
            return 16;
        case 0xF0: //LDH A, [a8]
            regs_.a = mmu_.read(uint16_t(0xFF00 + fetch8()));
            return 12;
        case 0xF1: //POP AF
            regs_.setAf(pop16());
            return 12;
        case 0xF2: //LD A, [C]
            regs_.a = mmu_.read(uint16_t(0xFF00 + regs_.c));
            return 8;
        case 0xF3: //DI
            ime_ = false;
            imeDelay_ = 0;
            return 4;
        case 0xF5: //PUSH AF
            push16(regs_.getAf());
            return 16;
        case 0xF6: //OR n8
            orA(fetch8());
            return 8;
        case 0xF7: //RST $30
            push16(regs_.pc);
            regs_.pc = 0x0030;
            return 16;
        case 0xF8: //LD HL, SP+r8
            regs_.setHl(spOffset(fetch8()));
            return 12;
        case 0xF9: //LD SP, HL
            regs_.sp = regs_.getHl();
            return 8;
        case 0xFA: //LD A, [a16]
            regs_.a = mmu_.read(fetch16());
            return 16;
        case 0xFB: //EI
            imeDelay_ = 2;
            return 4;
        case 0xFE: //CP n8
            cpA(fetch8());
            return 8;
        case 0xFF: //RST $38 
            push16(regs_.pc);
            regs_.pc = 0x0038;
            return 16;
        default:
            return 4;
    }
}

int CPU::executeCB(uint8_t opcode) {
    uint8_t operand = opcode & 0x07;
    uint8_t bitIndex = (opcode >> 3) & 0x07;
    uint8_t value = readReg(operand);

    if (opcode < 0x40) {
        uint8_t result = value;
        switch (bitIndex) {
            case 0:
                result = rlc(value);
                break;
            case 1:
                result = rrc(value);
                break;
            case 2:
                result = rl(value);
                break;
            case 3:
                result = rr(value);
                break;
            case 4:
                result = sla(value);
                break;
            case 5:
                result = sra(value);
                break;
            case 6:
                result = swap(value);
                break;
            case 7:
                result = srl(value);
                break;
        }

        writeReg(operand, result);
        return operand == 6 ? 16 : 8;
    }

    if (opcode < 0x80) {
        bit(bitIndex, value);
        return operand == 6 ? 12 : 8;
    }

    if (opcode < 0xC0) {
        writeReg(operand, res(bitIndex, value));
        return operand == 6 ? 16 : 8;
    }

    writeReg(operand, set(bitIndex, value));
    return operand == 6 ? 16 : 8;
}
