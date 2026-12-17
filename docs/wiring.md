# Wiring and board integration

[Original circuit drawing](LightTimer_B_Circuit.png) · [Four-page assembly and scale guide](LightTimer_B_Guide.pdf) · [Component list](../hardware/BOM.csv)

## Rev B carrier

The board carries low-voltage logic. Supply the classic 5 V Nano through its USB connector. The Nano 5 V node feeds the module rail through F1. The original guide specifies a 0.5 A hold fuse. Check the actual load and voltage drop at the modules. Keep this enclosure dry and outside the humid growing space.

| Interface | Connection | Detail |
| --- | --- | --- |
| J2 LCD control | Nano D12 → 4 RS, D11 → 6 E | Pin 5 RW to GND |
| J2 LCD data | D5 → 11, D4 → 12, D3 → 13, D2 → 14 | DB4 through DB7 in order. Pins 7–10 unused. |
| J2 LCD power | Pin 1 GND, 2 VCC, 3 RV1 wiper | Pin 15 via R2, 16 to GND |
| J3 clock | Pin 3 SCL → A5, 4 SDA → A4 | DS3231 at 0x68. Pins 1 and 2 unused. Pin 5 VCC, 6 GND. |
| J4 lamp interface | Pin 1 VCC, 2 GND, 3 IN → D7 | Active-low relay module with its own driver. R1 biases IN high at reset. |

**D7 on the Nano controls the relay. DB7 on the display connects to D2.** Fit R3/R4 only after checking the pull-ups already present on the bus. Match the actual module pin order before soldering. Confirm the RTC module's battery and charging arrangement with its manufacturer.

The only external contact circuit in this design is an isolated low-voltage control input through COM and NO, at most 12 V DC and 100 mA per the source guide. Leave NC open. Keep mains voltage, extension-cord wiring and load power outside the board and printed case. Use appropriate rated equipment for the actual loads.

![Rev B circuit drawing](LightTimer_B_Circuit.png)

## Chamber extension

This optional wiring is **absent from the Rev B PCB and fabrication ZIP**. Use a separate Nano interposer or a breakout harness for D8, D9 and A0. Verify the enclosure clearance again with that hardware installed. A carrier revision is needed for integrated connectors.

| External part | Signal | Power and interface |
| --- | --- | --- |
| SHT31 breakout | SDA A4, SCL A5 in parallel with J3 | Use a breakout rated for 5 V supply and bus levels. Set address 0x44. Check total pull-up strength. |
| Photoresistor | A0 at divider midpoint | Fused VCC → photoresistor → A0 → 10 kΩ → GND. Higher counts mean brighter. |
| Ventilation | D8 → active-high logic enable | 10 kΩ pull-down at driver input. Use a rated DC driver and load protection. |
| Humidification | D9 → active-high logic enable | 10 kΩ pull-down at driver input. Use a unit with an enable input and separate low-water protection. |

Use external supplies sized for the fan and humidifier. The Nano pins carry logic signals only. Share the logic reference with non-isolated driver inputs and follow the manufacturer's isolation arrangement for isolated devices. Do not feed load current through the Nano or module fuse. Keep moisture and mist away from the electronics. Independent fail-off protection is essential for any real installation.

Mount the air sensor near canopy height, outside the mist plume and away from the fan outlet. Aim the light divider at the tray. Measure dark and illuminated counts with the panel test before setting thresholds. It cannot measure PAR or distinguish sunlight from the lamp.

## References

- [Arduino Nano hardware](https://docs.arduino.cc/hardware/nano/)
- [DS3231 timing and status registers](https://www.analog.com/media/en/technical-documentation/data-sheets/ds3231.pdf)
- [SHT31 breakout pinout](https://learn.adafruit.com/adafruit-sht31-d-temperature-and-humidity-sensor-breakout/pinouts)
- [SHT3x single-shot commands, frame format and CRC](https://admin.sensirion.com/media/documents/213E6A3B/63A5A569/Datasheet_SHT3x_DIS.pdf)
