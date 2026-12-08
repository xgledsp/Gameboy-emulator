#include "MMU.h"
#include <iostream>

#include "../cartridge/Cartridge.h"
#include "../ppu/PPU.h"
#include "../joypad/Joypad.h"

MMU::MMU(Cartridge& cart, PPU& ppu, Joypad& joypad)
    : cart_(cart), ppu_(ppu), joypad_(joypad) {}

void MMU::tick(uint32_t cycles) {
    if (joypad_.takeInterrupt()) {
        if_ |= 0b0001'0000; //joypad interrupt
    }

    for (uint32_t i = 0; i < cycles; ++i) {
        uint16_t oldCounter = divCounter_;
        ++divCounter_;

        if ((tac_ & 0b0000'0100) == 0) {
            continue;
        }

        uint8_t bit;
        switch (tac_ & 0b0000'0011) {
            case 0: bit = 9; break; //4096 Hz
            case 1: bit = 3; break; //262144 Hz
            case 2: bit = 5; break; //65536 Hz
            default: bit = 7; break; //16384 Hz
        }

        const uint16_t mask = uint16_t(1u << bit);
        if ((oldCounter & mask) != 0 && (divCounter_ & mask) == 0) {
            if (tima_ == 0xFF) {
                tima_ = tma_;
                if_ |= 0b0000'0100; //timer interrupt
            } else {
                ++tima_;
            }
        }
    }
}

//https://gbdev.io/pandocs/Memory_Map.html
uint8_t MMU::read(uint16_t addr) {
    //ROM
    if (addr <= 0x7FFF)
        return cart_.read(addr);

    //VRAM
    if (addr >= 0x8000 && addr <= 0x9FFF) {
        if (!ppu_.cpuCanAccessVRAM())
            return 0xFF;

        return ppu_.readVRAM(addr);
    }

    //External RAM
    if (addr >= 0xA000 && addr <= 0xBFFF)
        return cart_.read(addr);

    //WRAM
    if (addr >= 0xC000 && addr <= 0xDFFF)
        return wram_[addr - 0xC000];

    //Echo RAM
    if (addr >= 0xE000 && addr <= 0xFDFF)
        return wram_[addr - 0xE000];

    //OAM
    if (addr >= 0xFE00 && addr <= 0xFE9F) {
        if (!ppu_.cpuCanAccessOAM())
            return 0xFF;

        return ppu_.readOAM(addr);
    }

    //Interrupt flag
    if (addr == 0xFF0F)
        return getIf();

    //Serial
    if (addr == 0xFF01)
        return sb_;
    if (addr == 0xFF02)
        return sc_;

    //Timer
    if (addr >= 0xFF04 && addr <= 0xFF07) {
        switch (addr) {
            case 0xFF04: return uint8_t(divCounter_ >> 8);
            case 0xFF05: return tima_;
            case 0xFF06: return tma_;
            case 0xFF07: return uint8_t(tac_ | 0b1111'1000);
        }
    }

    //Joypad
    if (addr == 0xFF00)
        return joypad_.read();

    //https://gbdev.io/pandocs/Memory_Map.html#io-registers
    //LCD and DMG
    if (addr >= 0xFF40 && addr <= 0xFF4B)
        return ppu_.readRegister(addr);

    //HRAM
    if (addr >= 0xFF80 && addr <= 0xFFFE)
        return hram_[addr - 0xFF80];

    //Interrupt enable
    if (addr == 0xFFFF)
        return getIe();

    return 0xFF;
}

//https://gbdev.io/pandocs/Memory_Map.html
void MMU::write(uint16_t addr, uint8_t value) {
    //ROM
    if (addr <= 0x7FFF) {
        cart_.write(addr, value);
        return;
    }

    //VRAM
    if (addr >= 0x8000 && addr <= 0x9FFF) {
        if (ppu_.cpuCanAccessVRAM())
            ppu_.writeVRAM(addr, value);

        return;
    }

    //External RAM
    if (addr >= 0xA000 && addr <= 0xBFFF) {
        cart_.write(addr, value);
        return;
    }

    //WRAM
    if (addr >= 0xC000 && addr <= 0xDFFF) {
        wram_[addr - 0xC000] = value;
        return;
    }

    //Echo RAM
    if (addr >= 0xE000 && addr <= 0xFDFF) {
        wram_[addr - 0xE000] = value;
        return;
    }

    //OAM
    if (addr >= 0xFE00 && addr <= 0xFE9F) {
        if (ppu_.cpuCanAccessOAM())
            ppu_.writeOAM(addr, value);

        return;
    }

    //Interrupt flag
    if (addr == 0xFF0F) {
        setIf(value);
        return;
    }

    //Serial
    if (addr == 0xFF01) {
        sb_ = value;
        return;
    }
    if (addr == 0xFF02) {
        sc_ = value & 0b0111'1111;
        if (value & 0b1000'0000) {
            std::cout << char(sb_) << std::flush;
        }
        return;
    }

    //Timer
    if (addr >= 0xFF04 && addr <= 0xFF07) {
        switch (addr) {
            case 0xFF04: divCounter_ = 0; break;
            case 0xFF05: tima_ = value; break;
            case 0xFF06: tma_ = value; break;
            case 0xFF07: tac_ = value & 0b0000'0111; break;
        }
        return;
    }

    //Joypad
    if (addr == 0xFF00) {
        joypad_.writeSelectReadMode(value);
        return;
    }

    // DMA register (FF46)
    //PPU, nu kan 160 bytes doorgestuurd worden. zodat PPU handeling kan doen (OAM)
    if (addr == 0xFF46) {
        ppu_.writeRegister(addr, value);

        uint16_t sourceAddress = static_cast<uint16_t>(value) << 8;

        for (int i = 0; i < 0xA0; i++) {
            uint8_t data = read(sourceAddress + i);

            ppu_.writeOAM(0xFE00 + i, data);
        }

        return;
    }

    //https://gbdev.io/pandocs/Memory_Map.html#io-registers
    //LCD and DMG
    if (addr >= 0xFF40 && addr <= 0xFF4B) {
        ppu_.writeRegister(addr, value);
        return;
    }

    //HRAM
    if (addr >= 0xFF80 && addr <= 0xFFFE) {
        hram_[addr - 0xFF80] = value;
        return;
    }

    //Interrupt enable
    if (addr == 0xFFFF) {
        setIe(value);
        return;
    }

    return;
}

uint8_t MMU::getIe() {
    return ie_;
}

//Set Interupt Enable keep the first 3 bits 0
void MMU::setIe(uint8_t v) {
    ie_ = v & 0b0001'1111;
}

//Get Interupt Flag but return first 3 bits as 1
uint8_t MMU::getIf() {
    return if_ | 0b1110'0000;
}

//Set Interupt Flag
void MMU::setIf(uint8_t v) {
    if_ = v & 0b0001'1111;
}
