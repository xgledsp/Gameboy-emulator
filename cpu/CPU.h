#pragma once
#include <cstdint>
#include "Registers.h"

class MMU;

class CPU {
public:
    CPU(MMU& mmu) : mmu_(mmu) {}
    int step();

    Registers& getRegisters() { return regs_; }
    bool isHalted() const { return halted_; }

private:
    MMU& mmu_;
    Registers regs_;
    bool ime_ = false, halted_ = false;
    int imeDelay_ = 0;

    int execute(uint8_t opcode);
    int executeCB(uint8_t opcode);
    uint8_t fetch8();
    uint16_t fetch16();
    uint8_t readReg(uint8_t idx);
    void writeReg(uint8_t idx, uint8_t value);

    uint8_t inc8(uint8_t value);
    uint8_t dec8(uint8_t value);
    void addHL(uint16_t value);
    void daa();
    uint16_t spOffset(uint8_t offset);
    void push16(uint16_t value);
    uint16_t pop16();

    void addA(uint8_t value);
    void adcA(uint8_t value);
    void subA(uint8_t value);
    void sbcA(uint8_t value);
    void andA(uint8_t value);
    void xorA(uint8_t value);
    void orA(uint8_t value);
    void cpA(uint8_t value);

    uint8_t rlc(uint8_t value);
    uint8_t rrc(uint8_t value);
    uint8_t rl(uint8_t value);
    uint8_t rr(uint8_t value);
    uint8_t sla(uint8_t value);
    uint8_t sra(uint8_t value);
    uint8_t swap(uint8_t value);
    uint8_t srl(uint8_t value);

    //These four are added sepperatly because they are different from the prefixed shifts
    void rlca();
    void rrca();
    void rla();
    void rra();

    void bit(uint8_t bitIndex, uint8_t value);
    uint8_t res(uint8_t bitIndex, uint8_t value);
    uint8_t set(uint8_t bitIndex, uint8_t value);
};