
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

    romBankLow_ = 1;
    bankUpper_ = 0;
    bankingMode_ = 0;
    ramEnabled_ = false;

    return !rom_.empty();
}

uint8_t Cartridge::read(uint16_t addr) const {
    if (addr <= 0x3FFF) {
        size_t bank = 0;

        if (bankingMode_ == 1)
            bank = (static_cast<size_t>(bankUpper_ & 0x03) << 5);

        size_t romAddress = bank * 0x4000 + addr;
        return romAddress < rom_.size() ? rom_[romAddress] : 0xFF;
    }

    if (addr <= 0x7FFF) {
        size_t bank = (static_cast<size_t>(bankUpper_ & 0x03) << 5)
                    | (romBankLow_ & 0x1F);

        // MBC1 low bank value 0, 20, 40 and 60 are remapped upward.
        if ((bank & 0x1F) == 0)
            bank++;

        size_t bankCount = (rom_.size() + 0x3FFF) / 0x4000;
        if (bankCount == 0)
            return 0xFF;

        bank %= bankCount;

        size_t romAddress = bank * 0x4000 + (addr - 0x4000);
        return romAddress < rom_.size() ? rom_[romAddress] : 0xFF;
    }

    if (addr >= 0xA000 && addr <= 0xBFFF) {
        if (!ramEnabled_)
            return 0xFF;

        return ram_[addr - 0xA000];
    }

    return 0xFF;
}

void Cartridge::write(uint16_t addr, uint8_t value) {
    if (addr <= 0x1FFF) {
        ramEnabled_ = (value & 0x0F) == 0x0A;
        return;
    }

    if (addr <= 0x3FFF) {
        romBankLow_ = value & 0x1F;

        if (romBankLow_ == 0)
            romBankLow_ = 1;

        return;
    }

    if (addr <= 0x5FFF) {
        bankUpper_ = value & 0x03;
        return;
    }

    if (addr <= 0x7FFF) {
        bankingMode_ = value & 0x01;
        return;
    }

    if (addr >= 0xA000 && addr <= 0xBFFF) {
        if (ramEnabled_)
            ram_[addr - 0xA000] = value;

        return;
    }
}
