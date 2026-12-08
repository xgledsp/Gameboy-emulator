// #include "ppu/PPU.h"
// #include "window/Window.h"

// #include <SDL2/SDL.h>
// #include <array>
// #include <cstdint>
// #include <iostream>

// int main()
// {
//     PPU ppu;
//     Window window("Game Boy - PPU Tile Test");

//     if (!window.isOpen()) {
//         std::cerr << "SDL window kon niet worden geopend.\n";
//         return 1;
//     }

//     // LCD aan, background aan, unsigned tile addressing
//     ppu.writeRegister(0xFF40, 0x91);

//     // BGP: color indices 0,1,2,3 -> shades 0,1,2,3
//     ppu.writeRegister(0xFF47, 0xE4);

//     // Genereer vier verschillende 8x8 testtiles.
//     for (int tile = 0; tile < 4; ++tile) {
//         for (int row = 0; row < 8; ++row) {
//             uint8_t lowByte = 0;
//             uint8_t highByte = 0;

//             for (int x = 0; x < 8; ++x) {
//                 uint8_t colorIndex = 0;

//                 switch (tile) {
//                 case 0:
//                     // Verticale strepen: 0 en 1
//                     colorIndex = (x % 2 == 0) ? 0 : 1;
//                     break;

//                 case 1:
//                     // Verticale strepen: 2 en 3
//                     colorIndex = (x % 2 == 0) ? 2 : 3;
//                     break;

//                 case 2:
//                     // Checkerboard: 0 en 3
//                     colorIndex =
//                         ((x + row) % 2 == 0) ? 0 : 3;
//                     break;

//                 case 3:
//                     // Vier horizontale kleurbanden
//                     colorIndex = row / 2;
//                     break;
//                 }

//                 // Game Boy tile pixels zijn 2 bitplanes.
//                 int bit = 7 - x;

//                 lowByte |= (colorIndex & 0x01) << bit;
//                 highByte |= ((colorIndex >> 1) & 0x01) << bit;
//             }

//             uint16_t address =
//                 0x8000 + tile * 16 + row * 2;

//             ppu.writeVRAM(address, lowByte);
//             ppu.writeVRAM(address + 1, highByte);
//         }
//     }

//     // Vul de background tilemap met tiles 0 t/m 3.
//     for (int y = 0; y < 32; ++y) {
//         for (int x = 0; x < 32; ++x) {
//             uint8_t tileNumber = x % 4;

//             ppu.writeVRAM(
//                 0x9800 + y * 32 + x,
//                 tileNumber
//             );
//         }
//     }

//     // Render de achtergrond naar de framebuffer.
//     ppu.renderBackground();

//     std::cout << "PPU tile-test actief.\n";
//     std::cout << "Sluit het SDL-venster om te stoppen.\n";

//     while (window.isOpen()) {
//         window.processEvents();

//         // Framebuffer van de PPU weergeven.
//         window.render(ppu.getFrameBuffer());

//         SDL_Delay(16);
//     }

//     return 0;
// }




//boven is test




#include "cpu/CPU.h"
#include "mmu/MMU.h"
#include "ppu/PPU.h"
#include "cartridge/Cartridge.h"
#include "joypad/Joypad.h"
#include "window/Window.h"

#include <SDL2/SDL.h>

#include <cstdint>
#include <iostream>

int main(int argc, char* argv[])
{
    if (argc < 2) {
        std::cerr << "Gebruik: " << argv[0] << " game.gb\n";
        return 1;
    }

    // Cartridge
    Cartridge cartridge;

    if (!cartridge.loadFromFile(argv[1])) {
        return 1;
    }

    PPU ppu;
    Joypad joypad;
    MMU mmu(cartridge, ppu, joypad);
    CPU cpu(mmu);
    Window window("Game Boy Emulator");

    if (!window.isOpen()) {
        std::cerr << "SDL-window kon niet worden geopend.\n";
        return 1;
    }

    std::cout << "Emulator gestart.\n";

    uint32_t frameCycles = 0;
    uint32_t lastFrameTime = SDL_GetTicks();

    constexpr uint32_t CYCLES_PER_FRAME = 70224;
    constexpr uint32_t FRAME_TIME_MS = 1000 / 60;

    while (window.isOpen()) {
        window.processEvents();

        const Uint8* keys = SDL_GetKeyboardState(nullptr);

        joypad.setButton(Joypad::Button::Right, keys[SDL_SCANCODE_RIGHT] != 0);
        joypad.setButton(Joypad::Button::Left, keys[SDL_SCANCODE_LEFT] != 0);
        joypad.setButton(Joypad::Button::Up, keys[SDL_SCANCODE_UP] != 0);
        joypad.setButton(Joypad::Button::Down, keys[SDL_SCANCODE_DOWN] != 0);
        joypad.setButton(Joypad::Button::A, keys[SDL_SCANCODE_X] != 0);
        joypad.setButton(Joypad::Button::B, keys[SDL_SCANCODE_Z] != 0);
        joypad.setButton(Joypad::Button::Start, keys[SDL_SCANCODE_C] != 0);
        joypad.setButton(Joypad::Button::Select, keys[SDL_SCANCODE_V] != 0);

        // CPU voert instructie uit
        int cycles = cpu.step();

        if (cycles <= 0)
            cycles = 4;

        // CPU-cycles worden doorgegeven aan de PPU en de timer
        ppu.tick(static_cast<uint32_t>(cycles));
        mmu.tick(static_cast<uint32_t>(cycles));

        frameCycles += static_cast<uint32_t>(cycles);

        // PPU interrupt flags naar MMU
        uint8_t ppuInterrupts = ppu.getInterruptFlags();

        if (ppuInterrupts != 0) {
            mmu.setIf(mmu.getIf() | ppuInterrupts);
            ppu.clearInterruptFlags(ppuInterrupts);
        }

        // Presenteren naar de framebuffer/Vblank
        if (frameCycles >= CYCLES_PER_FRAME) {

            window.render(ppu.getFrameBuffer());

            frameCycles %= CYCLES_PER_FRAME;

            uint32_t now = SDL_GetTicks();
            uint32_t elapsed = now - lastFrameTime;

            if (elapsed < FRAME_TIME_MS)
                SDL_Delay(FRAME_TIME_MS - elapsed);

            lastFrameTime = SDL_GetTicks();
        }
    }

    std::cout << "Emulator gestopt.\n";
    return 0;
}
