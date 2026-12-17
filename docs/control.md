# Control logic

The original [Rev B sketch](../firmware/LightTimer_B/LightTimer_B.ino) controls only the scheduled light and display. The [chamber application](../firmware/chamber.cpp) adds feedback and independent requests for air exchange and humidification. Its [control policy](../firmware/control.h) can run on a desktop without Arduino libraries.

## Timing and fault checks

The RTC runs in local time. Its oscillator-stop flag, BCD fields and calendar date must be valid. The extension checks the clock every 500 ms and waits for a changing seconds field before enabling scheduled operation. Three seconds without a tick invalidates the clock. The ON boundary is inclusive and the OFF boundary exclusive. Equal endpoints mean always off. Wraparound intervals work across midnight.

Every two seconds the Nano sends the SHT31 a single-shot 0x2400 command. It returns to the main loop and reads six bytes at least 20 ms later. CRC-8 uses polynomial 0x31 and initial value 0xFF. Either failed checksum rejects the pair. A failed transaction invalidates the sample immediately. A six-second age check also rejects stale data. The control calculations use tenths of a degree and tenths of a percentage point. Output requests are recalculated on each loop.

## Decision table

These are engineering examples for a bench demonstration. Choose crop-specific conditions after calibration.

| Decision | Enter | Release | Effect |
| --- | --- | --- | --- |
| Daily light | 07:30 | 21:30 | Fourteen hours requested before interlocks |
| Heat ventilation | ≥28 °C | ≤25.5 °C | Fan demand |
| Humidity ventilation | ≥80% RH | ≤73% RH | Fan demand |
| Low humidity | ≤50% RH | ≥58% RH | Mist request when permitted |
| Lamp heat lockout | ≥33 °C | ≤29 °C | Suppress light and request fan |
| Light discrepancy | Unexpected light level for 30 s | Expected reading | Warning only in live mode |

Each threshold pair has memory. Once the fan starts at 28 °C, a drop to 27.9 °C leaves it running. The gap prevents rapid switching when readings hover at the boundary. The fan can only exchange air with the surroundings. This system has no active refrigeration, heater or independent dehumidifier.

The humidifier receives a maximum ten-second request followed by at least sixty seconds off. Ventilation wins even when the chamber is hot and dry. Loss of valid time suppresses light and mist. Ventilation remains available with a healthy air sensor. Invalid air data removes all three requests and preserves a previous heat lockout. Valid data can restore operation automatically. A reboot resets software timers. An independent shutdown is still needed for a jammed actuator or controller failure.

## Reading the LCD and serial log

L, F and H are the requested lamp, fan and humidifier states. SIM keeps the outputs inactive. RUN means the live output path was compiled. The second line shows whole °C and %RH or a fault message. The serial stream retains tenths.

At 9600 baud the chamber sketch emits a CSV header on boot and a row each second. Clock-setting messages are plain text. Skip those lines when importing the log.

| Fields | Meaning |
| --- | --- |
| ms, live, minute | Unsigned uptime, live flag, minutes since local midnight |
| clock_fault, air_fault | A one invalidates the corresponding reading. Disregard retained values. |
| temp_x10, rh_x10 | Divide by ten for °C and %RH |
| adc | A0 count, nominal range 0–1023 |
| lamp, fan, mist | Logical demands before pin polarity and output gating |
| hot, check_light | Heat lockout and sustained brightness mismatch |

The photoresistor uses separate dark and bright thresholds, initially 300 and 550 counts. A reading inside the band retains the last known state. It cannot prove that the relay contacts moved.

## Synthetic fault scenario

![Step chart of simulated actuator requests](response.svg)

The [fixture](../tests/replay.cpp) compresses changes into seconds to exercise every transition. The chart shows a ten-second mist pulse, a heat lockout, recovery, then loss of sensor data. It is a software test with synthetic inputs. It does not model chamber thermodynamics.
