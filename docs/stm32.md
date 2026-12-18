# RotorScope on NUCLEO-F401RE

This port reads the X axis of an ADXL345 over SPI and reports vibration levels through the ST-LINK virtual serial port. Host tests simulate register traffic. Physical measurements are still pending.

## Wiring

Disconnect power before wiring. Use a 3.3 V compatible ADXL345 breakout with four-wire SPI enabled and short leads. Follow the breakout schematic for its supply and I/O voltage pins. Never feed 5 V directly to the sensor.

| Nucleo Arduino header | ADXL345 |
| --- | --- |
| 3V3 | 3.3 V supply and VDD I/O if separate |
| GND | GND |
| D13 / PA5 | SCLK / SCL |
| D12 / PA6 | SDO / ALT ADDRESS |
| D11 / PA7 | SDI / SDA |
| D10 / PB6 | CS |

Keep CS under software control. Do not strap it high for I²C. D13 shares the user LED, so LED activity is not an alarm indication.

## Build and run

Install PlatformIO Core. From the repository root, connect the Nucleo ST-LINK USB port with a data cable. Uploading replaces the board's existing application.

```sh
pio run -e nucleo_f401re
pio run -e nucleo_f401re -t upload
pio device monitor -b 115200
```

Select the ST-LINK virtual COM port if prompted. Press reset with the monitor open to see the header. The firmware retries once per second if device ID or configuration readback fails. Check CS, power and the two data wires first.

## Read a frame

`rms_mg,peak_hz,alarm,gaps,dsp_us`

- RMS excludes DC. Peak is the strongest nonzero bin, rounded to the nearest Hz. At rest the peak can be dominated by noise.
- The nominal 1,600 samples/s clock gives 6.25 Hz bins and 160 ms frames. Three high frames assert after 480 ms of complete high frames. Two low frames clear after 320 ms. The desktop demo remains at 2,048 samples/s.
- Gaps counts discarded acquisition events, not lost samples. A full FIFO or a stall over 25 ms restarts acquisition. Invalid or saturated X values discard a partial frame. These events reset alarm streaks and retain the last alarm state. A disconnected sensor can leave that state stale.
- DSP time covers analysis only. The 32-entry FIFO holds about 20 ms, so check the entire polling delay including serial output. The firmware polls the sensor FIFO while the main loop is free. There is no DMA or interrupt capture.
- The sensor runs in full-resolution ±16 g mode. The conversion assumes 256 counts/g and checks for a zero least significant bit at this rate. Actual sensitivity and clock drift require calibration.

## Bench validation checklist

1. Place the sensor flat on a stationary surface. Record 60 seconds of rows. Check for stable output, no gaps and about 6.25 rows/s. Capture maximum DSP time.
2. With a calibrated vibration source aligned to X, apply a 100 Hz sine of 0.5 g peak. Expect bin 16 and roughly 354 mg RMS. The threshold band retains the previous alarm.
3. Increase to 0.8 g peak and verify three high frames assert. Return to rest and verify two low frames clear. Use a controlled test fixture and keep away from moving machinery.
4. Save the raw serial log, board revision, calibration and reference settings with any reported results. Do not use this prototype as a protection device.

For local software checks run `make test board-test` with NumPy, GCC and G++. The mock checks SPI commands, sign conversion, a known tone, threshold streaks, rail rejection, a full FIFO and a stalled sensor. Mock timing is synthetic.

## References

- [ST Nucleo-64 user manual UM1724](https://www.st.com/resource/en/user_manual/dm00105823-nucleo-f401re-user-manual-stmicroelectronics.pdf)
- [Analog Devices ADXL345 data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/adxl345.pdf)
- [PlatformIO Nucleo F401RE](https://docs.platformio.org/en/latest/boards/ststm32/nucleo_f401re.html)
