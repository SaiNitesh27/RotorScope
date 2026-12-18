#include <cassert>
#include <cmath>
#include <iostream>
#include "../src/main.cpp"

Port Serial;
Bus SPI;
uint32_t ticks;
uint8_t regs[64], cmd;
int pos;
void digitalWrite(int pin, int value) {
    assert(pin == 10);
    if (!value) pos = 0;
    else if (pos && cmd == 0xf2) assert(pos == 7);
}
uint8_t Bus::transfer(uint8_t byte) {
    if (pos++ == 0) { cmd = byte; return 0; }
    unsigned addr = (cmd & 63) + ((cmd & 64) ? pos - 2 : 0);
    assert(addr < 64);
    if (cmd & 128) return regs[addr];
    regs[addr] = byte;
    return 0;
}
void sample(int value) {
    regs[0x39] = 1;
    regs[0x32] = uint8_t(value);
    regs[0x33] = uint8_t(uint16_t(value) >> 8);
    ++ticks;
    loop();
}
void tone() {
    for (int i = 0; i < 256; ++i)
        sample(2 * int(std::lround(128 * std::sin(6.283185307179586*17*i/256))));
}
int main() {
    setup();
    loop();
    assert(!ready);
    regs[0] = 0xe5;
    loop();
    assert(ready && regs[0x2c] == 14 && regs[0x38] == 128);
    tone();
    assert(reading.peak_hz == 106 && reading.rms_mg >= 705 && reading.rms_mg <= 709);
    tone();
    sample(4094);
    assert(!monitor.high && gaps == 1);
    tone(); tone();
    assert(!reading.alarm);
    tone();
    assert(reading.alarm);
    sample(-256);
    assert(frame[0] == -1000);
    regs[0x39] = 32;
    loop();
    assert(!ready && !used && monitor.alarm && gaps == 2);
    loop();
    for (int i = 0; i < 512; ++i) sample(0);
    assert(!reading.alarm);
    ticks += 30;
    loop();
    assert(!ready && gaps == 3);
    std::cout << Serial.text;
}
