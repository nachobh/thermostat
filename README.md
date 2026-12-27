# Thermostat

[English](README.md) · [Español](README_es.md)

An ESP8266 thermostat built to replace an Eberle 17225 7007. Rev C uses a
NodeMCU Amica, a 4-inch DWIN touchscreen, an I²C SHT4x sensor and a 3D-printed
enclosure. The NodeMCU hosts the web interface for setpoint, operating mode,
fan, power and timer control.

## Rev C

| Topic | Guide |
|---|---|
| Board, connectors, enclosure and fabrication | [Rev C hardware](REV_C_EN.md) |
| NodeMCU configuration and compilation | [Firmware and DWIN protocol](firmware/thermostat_rev_b/DWIN_DGUS_REV_B_EN.md) |
| Controls and local API | [Web interface](firmware/thermostat_rev_b/WEB_UI_EN.md) |
| DGUS project and microSD packaging | [Update the touchscreen](pantalla_rev_c/REV_C_DISPLAY_EN.md) |
| Relay tests and Eberle control profile | [Eberle bench measurements](EBERLE_7007_BENCH_EN.md) |
| Choosing a 5 V supply | [Resistive load tests](POWER_SUPPLY_TESTS_EN.md) |

For a bench test, keep J20 disconnected from mains. Check the hardware guide
for the insulating barrier and installation requirements before commissioning.

## Earlier revisions

Rev B uses a cabled display on J2. The universal Rev A uses external load
switching with a low-voltage control board. Both designs and their fabrication
files remain in the repository. See the [Rev B notes](REV_B.md) and the
[Rev A build and ordering notes](PASOS_HASTA_PEDIDO.md), available in Spanish.

## Documentation languages

English is the default for the README and current guides. Each bilingual
guide links to its Spanish counterpart. Keep pin numbers, commands, file
paths and API fields in sync when updating either version.
