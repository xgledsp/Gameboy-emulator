#include "Cartridge.h"

#include <fstream>
#include <iterator>

//https://stackoverflow.com/questions/15138353/how-to-read-a-binary-file-into-a-vector-of-unsigned-chars
bool Cartridge::loadFromFile(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file)
        return false;

    rom_.assign(std::istreambuf_iterator<char>(file),
                std::istreambuf_iterator<char>());
                
    return !rom_.empty();
}

uint8_t Cartridge::read(uint16_t addr) const {
    if (addr <= 0x7FFF)
        return addr < rom_.size() ? rom_[addr] : 0xFF;

    if (addr >= 0xA000 && addr <= 0xBFFF)
        return ram_[addr - 0xA000];

    return 0xFF;
}

void Cartridge::write(uint16_t addr, uint8_t value) {
    if (addr >= 0xA000 && addr <= 0xBFFF) {
        ram_[addr - 0xA000] = value;
        return;
    }
}
