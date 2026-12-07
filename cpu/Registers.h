#pragma once
#include <cstdint>

class Registers {
public:
    static const uint8_t FLAG_Z = 0x80;
    static const uint8_t FLAG_N = 0x40;
    static const uint8_t FLAG_H = 0x20;
    static const uint8_t FLAG_C = 0x10;

    //These values are set during the boot rom (which we'll skip)
    uint8_t a = 0x01;
    uint8_t f = 0xB0;
    uint8_t b = 0x00;
    uint8_t c = 0x13;
    uint8_t d = 0x00;
    uint8_t e = 0xD8;
    uint8_t h = 0x01;
    uint8_t l = 0x4D;
    uint16_t pc = 0x0100;
    uint16_t sp = 0xFFFE;

    uint16_t getBc() const { 
        return uint16_t(b) << 8 | c;
    }

    void setBc(uint16_t v) {
        b = v >> 8; c = uint8_t(v);
    }

    uint16_t getDe() const {
        return uint16_t(d) << 8 | e;
    }

    void setDe(uint16_t v) {
        d = v >> 8; e = uint8_t(v);
    }
    
    uint16_t getHl() const {
        return uint16_t(h) << 8 | l;
    }

    void setHl(uint16_t v) {
        h = v >> 8; l = uint8_t(v);
    }

    uint16_t getAf() const {
        return uint16_t(a) << 8 | (f & 0xF0);
    }

    void setAf(uint16_t v) {
        a = v >> 8; f = uint8_t(v) & 0xF0;
    }

    bool checkFlag(uint8_t mask) const {
        return f & mask;
    }

    void setFlag(uint8_t mask, bool on) {
        f = on ? (f | mask) : (f & ~mask);
    }
};