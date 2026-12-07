




//replace the main with this to test the pixels.

#include "window/Window.h"

#include <array>
#include <cstdint>
#include <iostream>

int main()
{
    constexpr int W = Window::GAME_WIDTH;
    constexpr int H = Window::GAME_HEIGHT;

    Window window("Game Boy - SDL Pixel Test");

    if (!window.isOpen()) {
        std::cerr << "Window kon niet worden geopend\n";
        return 1;
    }

    std::array<uint8_t, W * H> framebuffer{};

    // Vier horizontale grijstinten
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            framebuffer[y * W + x] = static_cast<uint8_t>(x / 40);
        }
    }

    // Checkerboard in het midden
    for (int y = 40; y < 104; ++y) {
        for (int x = 40; x < 120; ++x) {
            if (((x / 8) + (y / 8)) % 2 == 0) {
                framebuffer[y * W + x] = 0;
            } else {
                framebuffer[y * W + x] = 3;
            }
        }
    }

    while (window.isOpen()) {
        window.processEvents();
        window.render(framebuffer);
    }

    return 0;
}