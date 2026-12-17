# Artificial Environment Simulator

**Photoperiod and climate control for a microgreens growing chamber**  
Arduino Nano · DS3231 · SHT31 · KiCad · OpenSCAD

Sunrise is a relay click at 07:30. Sunset is another at 21:30. The interesting question is what to do when the lights should be on, the chamber is overheating and the air is dry.

![Rev B enclosure design with the lid fitted and removed](docs/enclosure-view.png)

[Original timer](firmware/LightTimer_B/LightTimer_B.ino) · [Climate firmware](firmware/chamber.cpp) · [Wiring](docs/wiring.md) · [PCB files](hardware/) · [Enclosure](cad/) · [Tests](docs/testing.md)

## Two configurations

| | LightTimer Rev B | Chamber extension |
| --- | --- | --- |
| Primary function | Daily 14-hour light cycle | Coordinate light, ventilation and humidification |
| Feedback | DS3231 time validity | Time, air temperature, relative humidity and light level |
| Outputs | Active-low relay request on D7 | D7 plus fan on D8 and humidifier on D9 |
| Interface | Parallel 16×2 LCD and serial clock setup | LCD, fault indications and 1 Hz CSV telemetry |
| Hardware | Original 99 × 97 mm carrier and case | Requires additional breakout wiring and external drivers |

**Status** — The original timer sketch, PCB design, guide and case files are preserved. The climate controller is an AI-assisted firmware extension with software tests. The supplied Rev B board has no dedicated climate connectors. The added hardware, assembled fit and growing conditions remain unverified.

## How the controller makes decisions

The clock establishes the daily light window. During that window a high-temperature lockout can suppress the lamp. A fan request takes precedence over humidification, so the controller cannot ask for mist and immediately exhaust it. Separate start and stop thresholds reduce switching near the setpoint.

In the simulated run below, dry air starts a ten-second pulse. At 16 seconds, excessive heat removes the lamp request while the fan continues running. At 26 seconds a bad sensor reading clears all requests.

![Synthetic replay of a hot, dry chamber and a sensor dropout](docs/response.svg)

[Control thresholds and failure modes](docs/control.md) · [Reproduce this trace](tests/replay.cpp) · [Simulated data](tests/simulated.csv)

## Inspect the design

| Rev B carrier render | Engineering files |
| --- | --- |
| ![Bare Rev B PCB rendered from KiCad](docs/board.png) | [Four-page build guide](docs/LightTimer_B_Guide.pdf) · [Circuit and pin map](docs/LightTimer_B_Circuit.png) · [KiCad project](hardware/LightTimer_B.kicad_pro) · [Schematic](hardware/LightTimer_B.kicad_sch) · [PCB layout](hardware/LightTimer_B.kicad_pcb) · [Fabrication ZIP](hardware/LightTimer_B_PCB.zip) · [Parts list](hardware/BOM.csv) |

The enclosure includes an LCD window, recessed USB access, cable gland and separate board and lid posts. Open the [parametric CAD](cad/LightTimer_B.scad) or preview the [base](cad/Base.stl) and [lid](cad/Lid.stl) directly on GitHub.

## Run the simulation

No hardware is needed for these commands.

```sh
g++ -std=c++11 tests/control_test.cpp -o /tmp/light-check
/tmp/light-check
g++ -std=c++11 tests/replay.cpp -o /tmp/light-replay
/tmp/light-replay
```

## Build for a classic Nano

```sh
python -m pip install platformio
pio run -e rev_b -e chamber
```

Builds do not flash the board. Start with the [bench diagnostics](docs/testing.md). The **chamber** target computes requests with all three outputs inactive. **rev_b** operates the original relay on schedule. **chamber_live** enables the added control outputs. Review the [wiring and power limits](docs/wiring.md) before using either live configuration.

For the clock, choose 9600 baud and newline. Send `TYYYY-MM-DD HH:MM:SS` with the current local date and time. The RTC keeps its own time between resets when correctly backed up. Change the original schedule in the Arduino sketch or edit the extension's [control constants](firmware/control.h).

## Verification

All six Nano targets compiled locally. Nine desktop test groups passed, including a sweep of 3,519 temperature and humidity combinations. KiCad reported no ERC or DRC violations under the project rules. Both enclosure meshes are watertight in the geometric sense. The printed housing has no water-resistance rating.

[Build and test workflow](.github/workflows/verify.yml) · [Results and pending hardware checks](docs/testing.md) · [License](LICENSE)
