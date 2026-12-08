#pragma once
#include <cstdint>
#include <array>

class Cartridge;
class PPU;
class Joypad;

class MMU {
public:
    MMU(Cartridge& cart, PPU& ppu, Joypad& joypad);

    uint8_t read(uint16_t addr);
    void write(uint16_t addr, uint8_t value);
    void tick(uint32_t cycles);

    uint8_t getIe();
    void setIe(uint8_t v);
    
    uint8_t getIf();
    void setIf(uint8_t v);

private:
    Cartridge& cart_;
    PPU& ppu_;
    Joypad& joypad_;

    std::array<uint8_t, 0x2000> wram_{}; // 0xC000–0xDFFF
    std::array<uint8_t, 0x007F> hram_{}; // 0xFF80–0xFFFE

    uint8_t ie_ = 0; //Interupt
    uint8_t if_ = 0; //Interupt flag

    uint8_t sb_ = 0; //Serial transfer data
    uint8_t sc_ = 0; //Serial transfer control

    uint16_t divCounter_ = 0; //Internal divider, DIV is the upper byte
    uint8_t tima_ = 0;        //Timer counter
    uint8_t tma_ = 0;         //Timer modulo (reload value)
    uint8_t tac_ = 0;         //Timer control
};