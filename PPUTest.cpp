
#include "ppu/PPU.h"
#include <iostream>

int main()
{
    PPU ppu;

    // Tile 0: eerste rij
    // Low byte:  10101010
    // High byte: 11001100
    ppu.writeVRAM(0x8000, 0xAA);
    ppu.writeVRAM(0x8001, 0xCC);

    // Background map verwijst naar tile 0
    ppu.writeVRAM(0x9800, 0);
    ppu.writeVRAM(0x9801, 1);

    // Identity palette
    ppu.writeRegister(0xFF47, 0xE4);

    // LCD aan, BG aan, unsigned tile addressing
    ppu.writeRegister(0xFF40, 0x91);

    // Render de background
    ppu.renderBackground();

    const auto& frame = ppu.getFrameBuffer();

    const uint8_t expected[8] = {3, 2, 1, 0, 3, 2, 1, 0};

    bool passed = true;

    std::cout << "Expected: ";
    for (int x = 0; x < 8; x++)
    {
        std::cout << (int)expected[x] << " ";
    }

    std::cout << "\nActual:   ";
    for (int x = 0; x < 8; x++)
    {
        std::cout << (int)frame[x] << " ";
    }

    std::cout << "\n\n";

    // Test eerste rij
    for (int x = 0; x < 8; x++)
    {
        if (frame[x] != expected[x])
        {
            std::cout << "FAIL: pixel " << x
                      << ", expected " << (int)expected[x]
                      << ", got " << (int)frame[x]
                      << std::endl;

            passed = false;
        }
    }

    // Test pixels buiten de ingevulde tile
    for (int x = 8; x < 16; x++)
    {
        if (frame[x] != 0)
        {
            std::cout << "FAIL: pixel " << x
                      << " should be 0, got "
                      << (int)frame[x]
                      << std::endl;

            passed = false;
        }
    }

    // Test tweede rij van tile
    for (int x = 0; x < 8; x++)
    {
        if (frame[160 + x] != 0)
        {
            std::cout << "FAIL: second row pixel " << x
                      << " should be 0, got "
                      << (int)frame[160 + x]
                      << std::endl;

            passed = false;
        }
    }

    if (passed)
    {
        std::cout << "Background tests PASSED!" << std::endl;
        return 0;
    }
    else
    {
        std::cout << "Background tests FAILED!" << std::endl;
        return 1;
    }
}
