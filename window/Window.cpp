#include "Window.h"

#include <iostream>
#include <array>

Window::Window(const char* title)
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL init failed: "
                  << SDL_GetError() << '\n';
        return;
    }

    window_ = SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        GAME_WIDTH * SCALE,
        GAME_HEIGHT * SCALE,
        SDL_WINDOW_SHOWN
    );

    if (!window_) {
        std::cerr << "Window creation failed: "
                  << SDL_GetError() << '\n';
        SDL_Quit();
        return;
    }

    renderer_ = SDL_CreateRenderer(
        window_,
        -1,
        SDL_RENDERER_ACCELERATED
    );

    if (!renderer_) {
        std::cerr << "Renderer creation failed: "
                  << SDL_GetError() << '\n';

        SDL_DestroyWindow(window_);
        window_ = nullptr;
        SDL_Quit();
        return;
    }

    texture_ = SDL_CreateTexture(
        renderer_,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        GAME_WIDTH,
        GAME_HEIGHT
    );

    if (!texture_) {
        std::cerr << "Texture creation failed: "
                  << SDL_GetError() << '\n';

        SDL_DestroyRenderer(renderer_);
        SDL_DestroyWindow(window_);

        renderer_ = nullptr;
        window_ = nullptr;

        SDL_Quit();
        return;
    }

    SDL_RenderSetLogicalSize(
        renderer_,
        GAME_WIDTH,
        GAME_HEIGHT
    );

    open_ = true;
}

Window::~Window()
{
    if (texture_)
        SDL_DestroyTexture(texture_);

    if (renderer_)
        SDL_DestroyRenderer(renderer_);

    if (window_)
        SDL_DestroyWindow(window_);

    SDL_Quit();
}

bool Window::isOpen() const
{
    return open_;
}

void Window::processEvents()
{
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            open_ = false;
        }
    }
}

void Window::render(
    const std::array<uint8_t, GAME_WIDTH * GAME_HEIGHT>& framebuffer)
{
    if (!open_)
        return;

    std::array<uint32_t, GAME_WIDTH * GAME_HEIGHT> pixels{};

    // Game Boy 4-contrasten( nog meer kleurtjes !!!!!!!!)
    constexpr uint8_t shades[4] = {
        255, 192, 96, 0
    };

    for (size_t i = 0; i < framebuffer.size(); ++i) {
        uint8_t shade = framebuffer[i] & 0x03;
        uint8_t color = shades[shade];

        pixels[i] =
            0xFF000000 |
            (color << 16) |
            (color << 8) |
            color;
    }

    SDL_UpdateTexture(
        texture_,
        nullptr,
        pixels.data(),
        GAME_WIDTH * sizeof(uint32_t)
    );

    SDL_RenderClear(renderer_);
    SDL_RenderCopy(renderer_, texture_, nullptr, nullptr);
    SDL_RenderPresent(renderer_);
}