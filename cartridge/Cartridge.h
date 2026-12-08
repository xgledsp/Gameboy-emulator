#pragma once

#include <cstdint>
#include <array>
#include <string>
#include <vector>

class Cartridge {
public:
    Cartridge() = default;

    bool loadFromFile(const std::string& path);

    uint8_t read(uint16_t addr) const;
    void write(uint16_t addr, uint8_t value);

private:
    std::vector<uint8_t> rom_;
    std::array<uint8_t, 0x2000> ram_{}; // 0xA000–0xBFFF

    uint8_t romBankLow_ = 1;
    uint8_t bankUpper_ = 0;
    uint8_t bankingMode_ = 0;
    bool ramEnabled_ = false;
};
