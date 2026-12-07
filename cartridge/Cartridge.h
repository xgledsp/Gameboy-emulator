#pragma once

class Cartridge {
public:
    uint8_t read(uint16_t addr) const;
    void write(uint16_t addr, uint8_t value);

private:
    std::vector<uint8_t> rom_;
    std::array<uint8_t, 0x2000> ram_{}; // 0xA000–0xBFFF
}