# Gameboy-emulator


Mijn timing notes PPU:

mode 2:
OAM scan: 80 dots

mode 3:
min. duration 172 dots (omdat min. is zou deze nog kunnen veranderen.)

totale mode 2 + mode 3 = 252 dots

totale dots per scanline: 456 dots


visible scanlines (LY 0-143) : dus 144
laatste scanline nummer: 153 (kijk naar Vblank wappie)
totale scanlines per frame (LY 0-153): dus 154

HBlank is totale dots - mode 2 en 3: dus 456 - 252 = 204 dots

totale dots per frame is totale dots x totale scanline per frame: 456 x 154 = 70224 dots per frame

## start de main op met de ppu. dan start een venster op.
g++ main.cpp window/Window.cpp ppu/PPU.cpp \
           $(sdl2-config --cflags) \
           -o gameboy \
           -lSDL2


## om pixels te testen vervang main met de pixeltest.cpp en run command.
g++ pixeltest.cpp window/Window.cpp $(sdl2-config --cflags) -o pixeltest -lSDL2


## huidige testmain met ppu link test
g++ -std=c++17 main.cpp cpu/CPU.cpp mmu/MMU.cpp ppu/PPU.cpp cartridge/Cartridge.cpp window/Window.cpp joypad/Joypad.cpp $(pkg-config --cflags --libs sdl2) -o gbe