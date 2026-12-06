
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

//LCD timing :)

void PPU::tick(uint32_t cycles) {
    if ((lcdc_ & 0x80) == 0)
        return;

    modeCycles_ += cycles;

    while (true) {
        uint8_t mode = getMode();

        uint32_t duration = 0;

        switch (mode) {
            case 2: duration = 80;  break;  // OAM
            case 3: duration = 172; break;  // Drawing
            case 0: duration = 204; break;  // HBlank
            case 1: duration = 456; break;  // VBlank
        }

        if (modeCycles_ < duration)
            break;

        modeCycles_ -= duration;

        if (mode == 2 || mode == 3) {
            //scanline modes
            updateMode();
        }
        else if (mode == 0) {
            ++ly_;

            if (ly_ == 144) {
                //vul VBlank in
                stat_ = (stat_ & 0xFC) | 1;
            }
            else {
                // Next visible scanline
                stat_ = (stat_ & 0xFC) | 2;
            }
        }
        else if (mode == 1) {
            ++ly_;

            if (ly_ > 153)
                ly_ = 0;

            if (ly_ < 144)
                stat_ = (stat_ & 0xFC) | 2;
        }

        updateMode();
    }
}

void PPU::updateMode() {
    if ((lcdc_ & 0x80) == 0)
        return;

    uint8_t mode;

    if (ly_ >= 144) {
        mode = 1;
    }
    else if (modeCycles_ < 80) {
        mode = 2;
    }
    else if (modeCycles_ < 252) {
        mode = 3;
    }
    else {
        mode = 0;
    }

    stat_ = (stat_ & 0xFC) | mode;

    // belangrijke ly == lyc check
    if (ly_ == lyc_)
        stat_ |= 0x04;
    else
        stat_ &= ~0x04;
}

uint8_t PPU::getLY() const {
    return ly_;
}

uint8_t PPU::getMode() const {
    return stat_ & 0x03;
}



