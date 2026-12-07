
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
    if ((lcdc_ & 0x80) == 0) {
        return;
    }

    modeCycles_ += cycles;

    while (modeCycles_ >= 456) {
        modeCycles_ -= 456;

        ly_++;

        if (ly_ > 153) {
            ly_ = 0;
        }
    }

    updateMode();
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

    // ly == lyc check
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

uint8_t PPU::getTilePixel(uint8_t tileNumber, uint8_t x, uint8_t y) const
{
    if (x >= 8 || y >= 8)
    {
        return 0;
    }

    int tileAddress;

    // uitzoeken waar de tile begint. dan controlleert bit 4 van LCDC . 
    if (lcdc_ & 0x10)
    {
        tileAddress = 0x8000 + tileNumber * 16;
    }
    else
    {
        int signedTileNumber = tileNumber;

        if (signedTileNumber >= 128)
        {
            signedTileNumber -= 256;
        }

        tileAddress = 0x9000 + signedTileNumber * 16;
    }

    // rij heeft 2 bytes
    int rowAddress = tileAddress + y * 2;

    uint8_t lowByte = readVRAM(rowAddress);
    uint8_t highByte = readVRAM(rowAddress + 1);

    // links is bit 7, rechts is bit 0
    int bitPosition = 7 - x;

    uint8_t lowBit = (lowByte >> bitPosition) & 1;
    uint8_t highBit = (highByte >> bitPosition) & 1;

    return (highBit << 1) | lowBit;
}


void PPU::renderBackground()
{
    for (int y = 0; y < 144; y++)
    {
        for (int x = 0; x < 160; x++)
        {
            uint8_t colorIndex = 0;

            // Background uitgeschakeld
            if (lcdc_ & 0x01)
            {
                // Scrollpositie meenemen
                int worldX = (x + scx_) & 0xFF;
                int worldY = (y + scy_) & 0xFF;

                int tileX = worldX / 8;
                int tileY = worldY / 8;

                // LCDC bit 3 kiest de background tilemap
                int mapAddress;

                if (lcdc_ & 0x08)
                {
                    mapAddress = 0x9C00;
                }
                else
                {
                    mapAddress = 0x9800;
                }

                int tileMapAddress =
                    mapAddress + tileY * 32 + tileX;

                uint8_t tileNumber = readVRAM(tileMapAddress);

                int pixelX = worldX % 8;
                int pixelY = worldY % 8;

                colorIndex = getTilePixel(
                    tileNumber,
                    pixelX,
                    pixelY
                );
            }

            // grijstintjes :)
            uint8_t shade = (bgp_ >> (colorIndex * 2)) & 0x03;

            framebuffer_[y * 160 + x] = shade;
        }
    }
}

const std::array<uint8_t, 160 * 144>& PPU::getFrameBuffer() const
{
    return framebuffer_;
}