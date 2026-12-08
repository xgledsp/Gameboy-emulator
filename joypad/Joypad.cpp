#include "Joypad.h"

uint8_t Joypad::read() const {
    return uint8_t(0xC0 | select_ | lowNibble());
}

void Joypad::writeSelectReadMode(uint8_t value) {
    select_ = value & 0x30;
    updateInterrupt();
}

void Joypad::setButton(Button button, bool pressed) {
    uint8_t mask = static_cast<uint8_t>(button);

    if (pressed) {
        pressed_ |= mask;
    } else {
        pressed_ &= uint8_t(~mask);
    }

    updateInterrupt();
}

//We keep track of the pressed bits by setting them to 1 when reading we reverse the bits
void Joypad::releaseAll() {
    pressed_ = 0x00;
    updateInterrupt();
}

bool Joypad::takeInterrupt() {
    bool pending = interruptPending_;
    interruptPending_ = false;
    return pending;
}

uint8_t Joypad::lowNibble() const {
    uint8_t low = 0b000'1111;

    if ((select_ & 0b0001'0000) == 0) {
        low &= uint8_t(~pressed_ & 0b000'1111);
    }

    if ((select_ & 0b0010'0000) == 0) {
        low &= uint8_t(~(pressed_ >> 4) & 0b000'1111);
    }

    return low;
}

void Joypad::updateInterrupt() {
    uint8_t current = lowNibble();

    if ((previousLines_ & uint8_t(~current)) != 0) {
        interruptPending_ = true;
    }

    previousLines_ = current;
}
