#pragma once
#include <cstdint>
#include <string>
constexpr int D10 = 10, HIGH = 1, LOW = 0, OUTPUT = 1;
inline void pinMode(int, int) {}
void digitalWrite(int, int);
extern uint32_t ticks;
inline uint32_t millis() { return ticks; }
inline uint32_t micros() { return ticks * 1000; }
inline void delay(unsigned n) { ticks += n; }
inline void delayMicroseconds(unsigned) {}
struct Port {
    std::string text;
    void begin(int) {}
    void print(char c) { text += c; }
    template<class T> void print(T v) { text += std::to_string(v); }
    void println(const char *s) { text += s; text += '\n'; }
    void println(uint32_t v) { print(v); text += '\n'; }
};
extern Port Serial;
