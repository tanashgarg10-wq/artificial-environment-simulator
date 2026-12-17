# Rev B enclosure

![Closed case and open assembly from the original design guide](../docs/enclosure-view.png)

These are the original LightTimer B models. The [OpenSCAD source](LightTimer_B.scad) accepts base, lid or assembled as its part selector. [Base.stl](Base.stl) and [Lid.stl](Lid.stl) are separate print files in millimetres. The lid is already exterior-down.

| Feature | Nominal dimension |
| --- | --- |
| Carrier | 99 × 97 × 1.6 mm |
| Main shell | 120 × 116 × 42 mm assembled |
| Outer envelope with ears and USB eye | 130 × 137 × 42 mm before plugs |
| PCB hole spacing | 91 × 89 mm |
| LCD opening | 69 × 19.5 mm |
| Clear lens | 77 × 27 × 1 mm |
| Mini-B opening | 18 × 12 mm |
| Cable gland | 12.5 mm hole for M12 |

Start with PETG, 0.20 mm layers, three walls and 100% scale. Keep the base floor on the bed. Check bridges and the 2.6 mm pilots before fitting screws. Use four M3 × 6 screws for the carrier and four M3 × 8 screws for the lid. Dry-fit the USB plug, lens, battery holder and gland before bonding the window.

Print page 2 of the [guide](../docs/LightTimer_B_Guide.pdf) at actual size and check the 50 mm scale mark. A different Nano connector, stacked breakout or changed module height can invalidate the fit. This case has no ingress rating. Keep it outside the chamber and away from condensation.
