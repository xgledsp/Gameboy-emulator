#pragma once
#include <cstdint>
#include <array>

class Cartridge;
class PPU;

class MMU {
public:
    MMU(Cartridge& cart, PPU& ppu);

    uint8_t read(uint16_t addr);
    void write(uint16_t addr, uint8_t value);
    
    uint8_t getIe();
    void setIe(uint8_t v);
    
    uint8_t getIf();
    void setIf(uint8_t v)

private:
    Cartridge& cart_;
    PPU& ppu_;

    std::array<uint8_t, 0x2000> wram_{}; // 0xC000–0xDFFF
    std::array<uint8_t, 0x007F> hram_{}; // 0xFF80–0xFFFE

    uint8_t ie_ = 0; //Interupt
    uint8_t if_ = 0; //Interupt flag

    
    //extra line
    //We hebben de andere memory adressen nog niet nodig.
    //VRAM en AOM zitten in de PPU class
    //https://gbdev.io/pandocs/Memory_Map.html
};