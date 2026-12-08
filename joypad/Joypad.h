#pragma once

#include <cstdint>

//https://gbdev.io/pandocs/Joypad_Input.html
class Joypad {
public:
    enum class Button : uint8_t {
        Right = 0b0000'0001,
        Left =  0b0000'0010,
        Up =    0b0000'0100,
        Down =  0b0000'1000,
        A =     0b0001'0000,
        B =     0b0010'0000,
        Select= 0b0100'0000,
        Start = 0b1000'0000
    };

    uint8_t read() const;
    void writeSelectReadMode(uint8_t value);

    void setButton(Button button, bool pressed);
    void releaseAll();

    bool takeInterrupt();

private:
    uint8_t select_ = 0x00;
    uint8_t pressed_ = 0x00;
    uint8_t previousLines_ = 0b0000'1111;
    bool interruptPending_ = false;

    uint8_t lowNibble() const;
    void updateInterrupt();
};
