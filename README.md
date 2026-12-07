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


