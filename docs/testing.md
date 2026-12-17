# Verification and bench plan

## Reproduce software checks

Run from the repository root. The host programs need a C++11 compiler. Python 3 regenerates the SVG without additional packages.

```sh
g++ -std=c++11 -Wall -Wextra -Werror tests/control_test.cpp -o /tmp/light-check
/tmp/light-check
g++ -std=c++11 -Wall -Wextra -Werror tests/replay.cpp -o /tmp/light-replay
/tmp/light-replay > /tmp/replay.csv
diff -u tests/simulated.csv /tmp/replay.csv
python3 tests/plot.py
python3 -m pip install platformio
pio run -e rev_b -e chamber -e chamber_live -e bus_test -e air_test -e panel_test
```

The nine control groups check every minute in a day, overnight schedules, temperature and humidity hysteresis, heat lockout, timed pulses, mutual exclusion, missing or stale data, unsigned timer wraparound, light feedback and corrupted sensor frames. The interlock sweep covers 51 temperature values × 69 humidity values. The separate replay covers twelve synthetic samples. Hardware communication and physical switching require bench work.

## Local build snapshot

Measured with PlatformIO's Atmel AVR platform 5.1.0, Classic Nano ATmega328P target and LiquidCrystal 1.0.7. The RAM column is linker-reported static usage, excluding runtime stack and heap.

| Target | Flash / 30,720 B | RAM / 2,048 B | Purpose |
| --- | ---: | ---: | --- |
| rev_b | 8,490 | 516 | Original 14-hour timer |
| chamber | 10,426 | 584 | Dry-run controller |
| chamber_live | 10,694 | 592 | Output-enabled controller |
| bus_test | 3,904 | 408 | Known I²C addresses |
| air_test | 6,610 | 434 | Temperature and humidity |
| panel_test | 4,296 | 410 | LCD and relative light |

## Mechanical and electrical design checks

KiCad 10.0.8 with its standard libraries reported zero schematic ERC errors or warnings, zero board DRC violations, zero unconnected pads and zero schematic mismatches under the supplied project rules. Both STL meshes are closed volumes. The fabrication archive contains seven Gerber layers and two drill files. The archive passed a ZIP integrity check. These checks do not establish electrical performance, manufacturing suitability or physical clearance.

```sh
kicad-cli sch erc --exit-code-violations -o /tmp/erc.rpt hardware/LightTimer_B.kicad_sch
kicad-cli pcb drc --schematic-parity --exit-code-violations -o /tmp/drc.rpt hardware/LightTimer_B.kicad_pcb
unzip -t hardware/LightTimer_B_PCB.zip
```

## Bench sequence • pending

Start without actuators, with relay contacts disconnected. Flash only the selected test target, for example `pio run -e bus_test -t upload`. Read serial output at 9600 baud. All three test programs hold the outputs inactive.

- [ ] **Carrier fit** — check print scale, connector orientation, battery access, USB clearance and rail continuity.
- [ ] **Bus** — expect 68 ACK for the RTC and 44 ACK only when the extension is attached. An ACK alone does not identify a device.
- [ ] **Panel** — confirm all sixteen characters are visible. Compare covered and illuminated A0 counts with the divider fitted. A floating A0 cannot be interpreted.
- [ ] **Air** — compare readings with a reference instrument after settling. Power down before removing the sensor. Confirm INVALID with the sensor absent.
- [ ] **Dry run** — flash chamber, check live=0, verify output voltages remain inactive and confirm the RTC ticks after setting local time.
- [ ] **Boundary tests** — set the clock just before each transition and confirm requests at 07:30 and 21:30. Restore actual local time afterwards.
- [ ] **Fault recovery** — check lost time, disconnected air sensor, hot and dry inputs, moisture pulse limits and light mismatch with indicator loads before using any external equipment.
- [ ] **Installation** — independently review load interfaces, overheating protection, condensate management and low-water cutoff. Record hardware revision, calibration, firmware commit, observations and corrective action.

No physical checks are marked complete.
