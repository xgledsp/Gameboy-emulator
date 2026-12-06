
#include "PPU.h"

PPU::PPU() = default;


// VRAM

uint8_t PPU::readVRAM(uint16_t addr) const {
    if (addr < 0x8000 || addr > 0x9FFF)
        return 0xFF;

    return vram_[addr - 0x8000];
}

void PPU::writeVRAM(uint16_t addr, uint8_t value) {
    if (addr < 0x8000 || addr > 0x9FFF)
        return;

    vram_[addr - 0x8000] = value;
}



// OAM

uint8_t PPU::readOAM(uint16_t addr) const {
    if (addr < 0xFE00 || addr > 0xFE9F)
        return 0xFF;

    return oam_[addr - 0xFE00];
}

void PPU::writeOAM(uint16_t addr, uint8_t value) {
    if (addr < 0xFE00 || addr > 0xFE9F)
        return;

    oam_[addr - 0xFE00] = value;
}


//LCD registers

uint8_t PPU::readRegister(uint16_t addr) const {
    switch (addr) {
        case 0xFF40: return lcdc_;
        case 0xFF41: return stat_;
        case 0xFF42: return scy_;
        case 0xFF43: return scx_;
        case 0xFF44: return ly_;
        case 0xFF45: return lyc_;
        case 0xFF46: return dma_;
        case 0xFF47: return bgp_;
        case 0xFF48: return obp0_;
        case 0xFF49: return obp1_;
        case 0xFF4A: return wy_;
        case 0xFF4B: return wx_;
        default:     return 0xFF;
    }
}

void PPU::writeRegister(uint16_t addr, uint8_t value) {
    switch (addr) {
        case 0xFF40:
            lcdc_ = value;

            if ((lcdc_ & 0x80) == 0) {
                ly_ = 0;
                modeCycles_ = 0;
                stat_ = (stat_ & 0xFC);
            }
            break;

        case 0xFF41:
            stat_ = (stat_ & 0x07) | (value & 0x78);
            break;

        case 0xFF42: scy_ = value; break;
        case 0xFF43: scx_ = value; break;


        // LY is read-only
        case 0xFF44: break;

        case 0xFF45: lyc_ = value; break;
        case 0xFF46: dma_ = value; break;
        case 0xFF47: bgp_ = value; break;
        case 0xFF48: obp0_ = value; break;
        case 0xFF49: obp1_ = value; break;
        case 0xFF4A: wy_ = value; break;
        case 0xFF4B: wx_ = value; break;

        default: break;
    }

    updateMode();
}


