#pragma once

#include <SDL2/SDL.h>
#include <array>
#include <cstdint>

class Window {
public:
    //link aan de PPU
    static constexpr int GAME_WIDTH = 160;
    static constexpr int GAME_HEIGHT = 144;
    static constexpr int SCALE = 4;
    void render(
        const std::array<uint8_t, GAME_WIDTH * GAME_HEIGHT>& framebuffer
    );

    //

    Window(const char* title);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool isOpen() const;
    void processEvents();


private:
    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* texture_ = nullptr;

    bool open_ = false;
};