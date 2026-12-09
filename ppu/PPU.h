
#pragma once

#include <cstdint>
#include <array>

class PPU {
public:
    PPU();

    uint8_t readVRAM(uint16_t addr) const;
    void writeVRAM(uint16_t addr, uint8_t value);

    uint8_t readOAM(uint16_t addr) const;
    void writeOAM(uint16_t addr, uint8_t value);

    uint8_t readRegister(uint16_t addr) const;
    void writeRegister(uint16_t addr, uint8_t value);

    void tick(uint32_t cycles);

    uint8_t getLY() const;
    uint8_t getMode() const;

    bool cpuCanAccessVRAM() const;
    bool cpuCanAccessOAM() const;

    void renderBackground();
    void renderScanline();

    const std::array<uint8_t, 160 * 144>& getFrameBuffer() const;

    // Nodig om te bepalen of een sprite achter de background hoort. onthoud dus kleurtjes
    std::array<uint8_t, 160 * 144> bgColorIndices_{};

    uint8_t getInterruptFlags() const;
    void clearInterruptFlags(uint8_t flags);

    void renderSprites();

private:
    std::array<uint8_t, 0x2000> vram_{};
    std::array<uint8_t, 0xA0> oam_{};

    // LCD registers
    uint8_t lcdc_ = 0x91;
    uint8_t stat_ = 0x85;
    uint8_t scy_ = 0;
    uint8_t scx_ = 0;
    uint8_t ly_ = 0;
    uint8_t lyc_ = 0;
    uint8_t dma_ = 0;
    uint8_t bgp_ = 0xFC;
    uint8_t obp0_ = 0xFF;
    uint8_t obp1_ = 0xFF;
    uint8_t wy_ = 0;
    uint8_t wx_ = 0;

    uint32_t modeCycles_ = 0;

    uint8_t windowLineCounter_ = 0;
    bool statInterruptLine_ = false;

    uint8_t interruptFlags_ = 0;

    void updateMode();

    std::array<uint8_t, 160 * 144> framebuffer_{};

    uint8_t getTilePixel(uint8_t tileNumber, uint8_t x, uint8_t y, bool sprite = false) const;

    void renderSpritesOnScanline(int y);

    uint16_t mode3End_ = 252;
    uint16_t pixelX_ = 0;
    bool spritesRendered_ = false;
    bool windowUsedOnCurrentLine_ = false;

    void renderPixel(uint16_t x);
};
