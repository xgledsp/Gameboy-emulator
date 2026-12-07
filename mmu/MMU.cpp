#include "MMU.h"
#include <iostream>

#include "../cartridge/Cartridge.h"
#include "../ppu/PPU.h"

MMU::MMU(Cartridge& cart, PPU& ppu) : cart_(cart), ppu_(ppu) {}

//https://gbdev.io/pandocs/Memory_Map.html
uint8_t MMU::read(uint16_t addr) {
    //ROM
    if (addr <= 0x7FFF)
        return cart_.read(addr);

    //VRAM
    if (addr >= 0x8000 && addr <= 0x9FFF)
        return ppu_.readVRAM(addr);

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
    if (addr >= 0xFE00 && addr <= 0xFE9F)
        return ppu_.readOAM(addr);

    //Interrupt flag
    if (addr == 0xFF0F)
        return getIf();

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
        ppu_.writeOAM(addr, value);
        return;
    }

    //Interrupt flag
    if (addr == 0xFF0F) {
        setIf(value);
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

    
    std::cout << "Tried to write to non existant or unimplemented memory adress!";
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
