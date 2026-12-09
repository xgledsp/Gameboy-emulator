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


// registers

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
        default: return 0xFF;
    }
}

void PPU::writeRegister(uint16_t addr, uint8_t value) {
    switch (addr) {
        case 0xFF40:
            lcdc_ = value;

            if ((lcdc_ & 0x80) == 0) {
                ly_ = 0;
                modeCycles_ = 0;
                stat_ &= 0xFC;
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

//tick
//interupts moeten aangepast worden naar connectie van CPU interupts!!! via memory
void PPU::tick(uint32_t cycles) {
    if ((lcdc_ & 0x80) == 0)
        return;

    while (cycles > 0) {
        modeCycles_++;
        cycles--;

        // Mode 3 eindigt na de pixeltransfer.
        mode3End_ = 252 + (scx_ & 0x07);

        if (ly_ < 144 &&
            modeCycles_ >= 92 + (scx_ & 0x07) &&
            modeCycles_ < mode3End_) {

            if (pixelX_ < 160) {
                renderPixel(pixelX_);
                pixelX_++;
            }
        }

        // Sprites worden na de background pixels toegepast.
        if (ly_ < 144 &&
            pixelX_ >= 160 &&
            !spritesRendered_) {
            renderSpritesOnScanline(ly_);
            spritesRendered_ = true;
        }

        updateMode();

        if (modeCycles_ >= 456) {
            modeCycles_ = 0;
            pixelX_ = 0;
            spritesRendered_ = false;

            if (windowUsedOnCurrentLine_)
                windowLineCounter_++;

            windowUsedOnCurrentLine_ = false;

            ly_++;

            // Start VBlank
            if (ly_ == 144) {
                interruptFlags_ |= 0x01;
            }

            // Frame afgerond :)
            if (ly_ > 153) {
                ly_ = 0;
                windowLineCounter_ = 0;
            }

            updateMode();
        }
    }
}

void PPU::updateMode() {
    if ((lcdc_ & 0x80) == 0) {
        statInterruptLine_ = false;
        return;
    }

    uint8_t mode;

    mode3End_ = 252 + (scx_ & 0x07);

    if (ly_ >= 144) {
        mode = 1;
    }
    else if (modeCycles_ < 80) {
        mode = 2;
    }
    else if (modeCycles_ < mode3End_) {
        mode = 3;
    }
    else {
        mode = 0;
    }

    stat_ = (stat_ & 0xFC) | mode;

    // LY == LYC coincidence flag
    if (ly_ == lyc_)
        stat_ |= 0x04;
    else
        stat_ &= ~0x04;

    // Combined STAT interrupt line
    bool statLine =
        ((mode == 0) && (stat_ & 0x08)) ||
        ((mode == 1) && (stat_ & 0x10)) ||
        ((mode == 2) && (stat_ & 0x20)) ||
        ((ly_ == lyc_) && (stat_ & 0x40));

    // Interrupt alleen op rising edge
    if (statLine && !statInterruptLine_)
        interruptFlags_ |= 0x02;

    statInterruptLine_ = statLine;
}


uint8_t PPU::getLY() const {
    return ly_;
}

uint8_t PPU::getMode() const {
    return stat_ & 0x03;
}

bool PPU::cpuCanAccessVRAM() const {
    if ((lcdc_ & 0x80) == 0)
        return true;

    return (stat_ & 0x03) != 3;
}

bool PPU::cpuCanAccessOAM() const {
    if ((lcdc_ & 0x80) == 0)
        return true;

    uint8_t mode = stat_ & 0x03;
    return mode != 2 && mode != 3;
}

uint8_t PPU::getInterruptFlags() const {
    return interruptFlags_;
}

void PPU::clearInterruptFlags(uint8_t flags) {
    interruptFlags_ &= ~flags;
}


// tile

uint8_t PPU::getTilePixel(uint8_t tileNumber, uint8_t x, uint8_t y, bool sprite) const {
    if (x >= 8 || y >= 8)
    {
        return 0;
    }

    int tileAddress;

    // uitzoeken waar de tile begint. dan controlleert bit 4 van LCDC
    if (sprite || (lcdc_ & 0x10)) {
        tileAddress = 0x8000 + tileNumber * 16;
    }
    else {
        int signedTileNumber = tileNumber;

        if (signedTileNumber >= 128)
            signedTileNumber -= 256;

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


// render

void PPU::renderBackground() {
    for (int y = 0; y < 144; y++) {

        for (int x = 0; x < 160; x++) {

            uint8_t colorIndex = 0;

            // Background uitgeschakeld
            if (lcdc_ & 0x01) {

                // Scrollpositie meenemen
                int worldX = (x + scx_) & 0xFF;
                int worldY = (y + scy_) & 0xFF;

                int tileX = worldX / 8;
                int tileY = worldY / 8;

                // LCDC bit 3 kiest de background tilemap
                int mapAddress = (lcdc_ & 0x08) ? 0x9C00 : 0x9800;

                int tileMapAddress =
                    mapAddress + tileY * 32 + tileX;

                uint8_t tileNumber = readVRAM(tileMapAddress);

                colorIndex = getTilePixel(
                    tileNumber,
                    worldX % 8,
                    worldY % 8
                );
            }

            // grijstintjes :)
            uint8_t shade = (bgp_ >> (colorIndex * 2)) & 0x03;
            framebuffer_[y * 160 + x] = shade;
        }
    }
}


void PPU::renderPixel(uint16_t x) {
    if (ly_ >= 144 || x >= 160)
        return;

    int y = ly_;
    uint8_t colorIndex = 0;

    bool windowEnabled =
        (lcdc_ & 0x21) == 0x21 &&
        y >= wy_ &&
        wx_ <= 166;

    int windowStartX = static_cast<int>(wx_) - 7;

    bool useWindow =
        windowEnabled &&
        static_cast<int>(x) >= windowStartX;

    if (lcdc_ & 0x01) {
        int worldX;
        int worldY;
        int mapAddress;

        if (useWindow) {
            worldX = static_cast<int>(x) - windowStartX;
            worldY = windowLineCounter_;
            windowUsedOnCurrentLine_ = true;

            mapAddress = (lcdc_ & 0x40)
                ? 0x9C00
                : 0x9800;
        }
        else {
            worldX = (static_cast<int>(x) + scx_) & 0xFF;
            worldY = (y + scy_) & 0xFF;

            mapAddress = (lcdc_ & 0x08)
                ? 0x9C00
                : 0x9800;
        }

        int tileX = worldX / 8;
        int tileY = worldY / 8;

        int tileMapAddress =
            mapAddress + tileY * 32 + tileX;

        uint8_t tileNumber = readVRAM(tileMapAddress);

        colorIndex = getTilePixel(
            tileNumber,
            worldX % 8,
            worldY % 8
        );
    }

    uint8_t shade =
        (bgp_ >> (colorIndex * 2)) & 0x03;

    int framebufferIndex = y * 160 + x;

    framebuffer_[framebufferIndex] = shade;
    bgColorIndices_[framebufferIndex] = colorIndex;
}

// Render one visible scanline
// methode redelijk zelfde als background
void PPU::renderScanline() {
    if (ly_ >= 144)
        return;

    int y = ly_;

    // Window is alleen actief wanneer: window en background enabled
    bool windowEnabled =
        (lcdc_ & 0x21) == 0x21 &&
        y >= wy_ &&
        wx_ <= 166;

    // Window begint op schermpositie WX - 7 (is gewoon zo)
    int windowStartX = static_cast<int>(wx_) - 7;

    for (int x = 0; x < 160; x++) {
        uint8_t colorIndex = 0;

        bool useWindow =
            windowEnabled &&
            x >= windowStartX;

        if (lcdc_ & 0x01) {
            int worldX;
            int worldY;
            int mapAddress;

            if (useWindow) {
                // coordinaten window
                worldX = x - windowStartX;
                worldY = y - wy_;

                mapAddress = (lcdc_ & 0x40)
                    ? 0x9C00
                    : 0x9800;
            }
            else {
                worldX = (x + scx_) & 0xFF;
                worldY = (y + scy_) & 0xFF;

                // bit 3 kueze de background tilemap.
                mapAddress = (lcdc_ & 0x08)
                    ? 0x9C00
                    : 0x9800;
            }

            //welke tile in de 32x32 tilemap is nodig
            int tileX = worldX / 8;
            int tileY = worldY / 8;

            int tileMapAddress =
                mapAddress + tileY * 32 + tileX;

            uint8_t tileNumber = readVRAM(tileMapAddress);

            // Pixelpositie binnen de 8x8 tile
            int pixelX = worldX % 8;
            int pixelY = worldY % 8;

            colorIndex = getTilePixel(
                tileNumber,
                pixelX,
                pixelY
            );
        }

        // nog meer kleurtjes :)
        uint8_t shade = (bgp_ >> (colorIndex * 2)) & 0x03;

        int framebufferIndex = y * 160 + x;

        framebuffer_[framebufferIndex] = shade;

        // sprites gebruiken deze. onthouden van kleurtjes
        bgColorIndices_[framebufferIndex] = colorIndex;
    }

    // Sprites worden boven de background/window getekend.
    renderSpritesOnScanline(y);
}


//framebuffer

const std::array<uint8_t, 160 * 144>& PPU::getFrameBuffer() const {
    return framebuffer_;
}

void PPU::renderSpritesOnScanline(int y) {
    // is ingeschakeld
    if ((lcdc_ & 0x02) == 0)
        return;

    //hoeveelheid pixels
    int spriteHeight = (lcdc_ & 0x04) ? 16 : 8;

    // Game Boy selecteert maximaal 10 sprites per scanline.
    struct Sprite {
        int x;
        int y;
        uint8_t tile;
        uint8_t attributes;
        int oamIndex;
    };

    Sprite visibleSprites[10];
    int visibleCount = 0;

    // OAM bevat 40 sprites, elk 4 bytes.
    for (int i = 0; i < 40; i++) {
        int oamAddress = 0xFE00 + i * 4;

        int spriteY = readOAM(oamAddress) - 16;
        int spriteX = readOAM(oamAddress + 1) - 8;

        uint8_t tile = readOAM(oamAddress + 2);
        uint8_t attributes = readOAM(oamAddress + 3);

        // raakt sprite scanline?
        if (y < spriteY || y >= spriteY + spriteHeight)
            continue;

        if (visibleCount >= 10)
            break;

        visibleSprites[visibleCount++] = {
            spriteX,
            spriteY,
            tile,
            attributes,
            i
        };
    }

    for (int screenX = 0; screenX < 160; screenX++) {

        int winningSprite = -1;
        int winningColor = 0;

        for (int i = 0; i < visibleCount; i++) {
            const Sprite& sprite = visibleSprites[i];

            if (screenX < sprite.x || screenX >= sprite.x + 8)
                continue;

            int pixelX = screenX - sprite.x;
            int pixelY = y - sprite.y;

            if (sprite.attributes & 0x20)
                pixelX = 7 - pixelX;

            if (sprite.attributes & 0x40)
                pixelY = spriteHeight - 1 - pixelY;

            uint8_t tileNumber = sprite.tile;

            if (spriteHeight == 16) {
                tileNumber &= 0xFE;

                if (pixelY >= 8) {
                    tileNumber++;
                    pixelY -= 8;
                }
            }

            uint8_t colorIndex =
                getTilePixel(tileNumber, pixelX, pixelY, true);

            // Transparante pixels tellen niet mee als winnaar.
            if (colorIndex == 0)
                continue;

            if (winningSprite == -1) {
                winningSprite = i;
                winningColor = colorIndex;
            }
            else {
                const Sprite& currentWinner =
                    visibleSprites[winningSprite];

                if (sprite.x < currentWinner.x ||
                    (sprite.x == currentWinner.x &&
                    sprite.oamIndex < currentWinner.oamIndex)) {
                    winningSprite = i;
                    winningColor = colorIndex;
                }
            }
        }

        //geen sprite op deze
        if (winningSprite == -1)
            continue;

        const Sprite& sprite = visibleSprites[winningSprite];

        int pixelX = screenX - sprite.x;
        int pixelY = y - sprite.y;

        // Attribute bit 5: horizontaal
        if (sprite.attributes & 0x20)
            pixelX = 7 - pixelX;

        // Attribute bit 6: verticaal
        if (sprite.attributes & 0x40)
            pixelY = spriteHeight - 1 - pixelY;

        uint8_t tileNumber = sprite.tile;

        // Bij 8x16 sprites worden twee tiles gebruikt
        if (spriteHeight == 16) {
            tileNumber &= 0xFE;

            if (pixelY >= 8) {
                tileNumber++;
                pixelY -= 8;
            }
        }

        // Haal de spritepixel uit de tiledata.
        uint8_t colorIndex = winningColor;

        // Spritekleur 0 = transparant
        if (colorIndex == 0)
            continue;

        int framebufferIndex = y * 160 + screenX;

        // bit 7:
        // niet transparant
        if (sprite.attributes & 0x80) {
            if (bgColorIndices_[framebufferIndex] != 0)
                continue;
        }

        // bit 4 kiest
        uint8_t palette =
            (sprite.attributes & 0x10) ? obp1_ : obp0_;

        uint8_t shade =
            (palette >> (colorIndex * 2)) & 0x03;

        framebuffer_[framebufferIndex] = shade;
    }
}

