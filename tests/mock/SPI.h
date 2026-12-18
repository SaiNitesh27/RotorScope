#pragma once
#include <cstdint>
constexpr int MSBFIRST = 1, SPI_MODE3 = 3;
struct SPISettings { SPISettings(int, int, int) {} };
struct Bus {
    void begin() {}
    void beginTransaction(SPISettings) {}
    uint8_t transfer(uint8_t);
    void endTransaction() {}
};
extern Bus SPI;
