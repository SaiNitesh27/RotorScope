// NUCLEO-F401RE, SPI1, ADXL345, X-axis. No device I/O in the DSP core.
#include <Arduino.h>
#include <SPI.h>
extern "C" {
#include "rotor.h"
}
static_assert(SAMPLE_HZ == 1600, "Match ADXL345 BW_RATE 0x0e");
namespace {
constexpr uint8_t ID = 0, RATE = 0x2c, POWER = 0x2d, FORMAT = 0x31;
constexpr uint8_t DATA = 0x32, FIFO = 0x38, STATUS = 0x39;
constexpr uint8_t CS = D10;
SPISettings settings(4000000, MSBFIRST, SPI_MODE3);
Workspace work;
Monitor monitor;
Reading reading;
int16_t frame[N_SAMPLES];
unsigned used;
uint32_t gaps, lastSample;
bool ready;

uint8_t reg(uint8_t addr, uint8_t value = 0) {
    SPI.beginTransaction(settings);
    digitalWrite(CS, LOW);
    SPI.transfer(addr);
    uint8_t response = SPI.transfer(value);
    digitalWrite(CS, HIGH);
    SPI.endTransaction();
    return response;
}
uint8_t readReg(uint8_t addr) { return reg(addr | 0x80); }

int32_t readX() {
    SPI.beginTransaction(settings);
    digitalWrite(CS, LOW);
    SPI.transfer(DATA | 0xc0); // read + multibyte
    uint16_t low = SPI.transfer(0);
    uint16_t raw = low | (uint16_t(SPI.transfer(0)) << 8);
    for (int i = 0; i < 4; ++i) SPI.transfer(0); // complete XYZ FIFO entry
    digitalWrite(CS, HIGH);
    SPI.endTransaction();
    delayMicroseconds(6); // allow FIFO to advance
    return raw < 32768 ? raw : int32_t(raw) - 65536;
}

void discard() {
    used = 0;
    monitor.high = monitor.low = 0; // preserve any active alarm
    ++gaps;
}

bool startSensor() {
    if (readReg(ID) != 0xe5) return false;
    reg(POWER, 0);
    reg(FIFO, 0);
    reg(FORMAT, 0x0b); // full resolution, +/-16 g
    reg(RATE, 0x0e);
    reg(FIFO, 0x80); // stream
    reg(POWER, 8);
    lastSample = millis();
    return readReg(FORMAT) == 0x0b && readReg(RATE) == 0x0e &&
           readReg(POWER) == 8 && readReg(FIFO) == 0x80;
}

void report() {
    uint32_t start = micros();
    analyze(&monitor, &work, frame, &reading);
    uint32_t elapsed = micros() - start;
    Serial.print(reading.rms_mg); Serial.print(',');
    Serial.print(reading.peak_hz); Serial.print(',');
    Serial.print(reading.alarm); Serial.print(',');
    Serial.print(gaps); Serial.print(',');
    Serial.println(elapsed);
}
}

void setup() {
    Serial.begin(115200);
    pinMode(CS, OUTPUT);
    digitalWrite(CS, HIGH);
    SPI.begin();
    Serial.println("rms_mg,peak_hz,alarm,gaps,dsp_us");
}

void loop() {
    if (!ready) {
        ready = startSensor();
        if (!ready) {
            Serial.println("# sensor unavailable; check SPI wiring");
            delay(1000);
        }
        return;
    }
    unsigned count = readReg(STATUS) & 0x3f;
    if (count >= 32 || uint32_t(millis() - lastSample) > 25) {
        discard();
        ready = false; // restart and flush after a full FIFO or stall
        Serial.println("# acquisition gap");
        return;
    }
    if (!count) return;
    int32_t x = readX();
    lastSample = millis();
    // At 1600 Hz the least significant bit is always zero.
    if (x <= -4096 || x >= 4094 || (x & 1)) {
        discard();
        return;
    }
    // Nominal 256 counts/g. Round symmetrically to milli-g.
    frame[used++] = int16_t((x * 1000 + (x < 0 ? -128 : 128)) / 256);
    if (used == N_SAMPLES) {
        used = 0;
        report();
    }
}
