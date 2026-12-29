# Comparing 5 V supplies for Rev C

[English](POWER_SUPPLY_TESTS_EN.md) · [Español](PRUEBAS_FUENTES_5V.md)

For the installed Rev C, the Samsung USB charger marked 5 V / 2 A gave
the most stable results in the user's comparison. Keep the charger intact
and use it as an external supply.

Compare the five candidate 5 V supplies at the same loads using a multimeter.
Among units with documented isolation and adequate ventilation, compare the
voltage drop, temperature rise and installed dimensions. Leave room for
wiring and insulation in the enclosure, and keep the supply away from the
SHT4x.

## Resistive load on the 5 V DC side

Use banks of 180 Ω resistors wired in parallel. Each resistor must be rated
for at least ¼ W. It dissipates about 0.139 W at 5 V and 0.153 W at 5.25 V.
Space the resistors apart on a non-combustible support and provide ventilation.

| Number of resistors | Nominal resistance | Current at 5 V | Total dissipation |
|---:|---:|---:|---:|
| 9 | 20 Ω | 0.25 A | 1.25 W |
| 18 | 10 Ω | 0.50 A | 2.50 W |
| 36 | 5 Ω | 1.00 A | 5.00 W |
| 54 | 3.33 Ω | 1.50 A | 7.50 W |
| 72 | 2.5 Ω | 2.00 A | 10.00 W |

1. Keep the thermostat separate and enclose or guard any exposed mains
   connections before powering the candidate supply. Probe only its isolated
   5 V DC output.
2. With the bank physically disconnected from the supply, measure its
   resistance. Measure the live output in **DC voltage** mode, first unloaded
   and then with 18 and 36 resistors. Power off between wiring changes.
3. Calculate current from measured voltage divided by measured resistance.
   For example, 4.91 V across 5.0 Ω is about 0.98 A. Compare voltage and
   temperature rise after the readings settle, using the same measurement
   point and cable for each supply.
4. Try 1.5 A or 2 A only if the supply rating and heat dissipation allow it.
   Use the [comparison sheet](comparar_fuentes.html) to record the results
   and export a CSV. Its interface is in Spanish.
5. Check the selected supply on the actual thermostat through J1 with USB
   disconnected and J20 clear. Run the display, Wi-Fi and all three relays in
   HEAT. The 1 A bank is a comparison load. The actual consumption remains
   to be measured, and the 1.1 A F1 PTC hold current decreases with heat.

A DC voltage reading checks load regulation. Ripple and short transients need
additional instrumentation. An isolation check is separate from the load test.

## Future reusable meter

The proposal is a 3–12 V DC inline meter targeting up to 3 A, using an OLED
and a Nano or RP2040. A suitable INA226 module with a 0.01 Ω shunt is one
option. The available inventory has no confirmed INA2xx, ACS712, power MOSFET
or LM358. A separate adjustable load rated for 2 A at 12 V would have to
dissipate up to 24 W.

- [Tiny-VA-Meter](https://github.com/KarlTorp/Tiny-VA-Meter) uses a Nano, INA219 and OLED.
- [Amp Meter](https://github.com/kc4ums/amp_meter) uses a Nano and INA226, with OLED and CSV options.
- [TinyLoad](https://github.com/wagiminator/ATtiny85-TinyLoad) is an adjustable load with temperature monitoring.
