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

## Enclosure and manufacturing files

The current Rev C enclosure is **v10**. Review its [interactive 3D render](carcasa/render_v10.html), [isometric view](carcasa/render_v10_iso.png), [exploded view](carcasa/render_v10_despiece.png), [screen-side view](carcasa/render_v10_cara_pantalla.png) and [rear view without the enclosure](carcasa/render_v10_trasera_sin_caja.png). Earlier interactive iterations are also available: [v2](carcasa/render_v2.html), [v3](carcasa/render_v3.html), [v4](carcasa/render_v4.html), [v5](carcasa/render_v5.html), [v6](carcasa/render_v6.html), [v7](carcasa/render_v7.html), [v8](carcasa/render_v8.html) and [v9](carcasa/render_v9.html). The generator and dimension drawing are in [`carcasa/`](carcasa/). STL exports are kept in the versioned `carcasa/stl*` directories, so check each directory's `LEEME.md` before printing. The v10 files currently provide the design and render; they are not a v10 STL package.

PCB design and fabrication outputs are grouped by revision under [`pcbway/`](pcbway/):

| Board | Fabrication guide and files |
|---|---|
| Rev C | [PCBWay upload guide](pcbway/thermostat_rev_c/PARA_SUBIR_PCBWAY/LEEME.md) · [design and order notes](pcbway/thermostat_rev_c/LEEME_PEDIDO.md) · Gerber ZIP, BOM, centroid files, assembly drawing and board previews in the same directory |
| Rev B | [order notes](pcbway/thermostat_rev_b/LEEME_PEDIDO.md) · Gerber ZIP, BOM, centroid files and board previews in the same directory |
| Universal Rev A | [pre-order guide](pcbway/thermostat_universal_rev_a/LEEME_ANTES_DE_PEDIR.md) · Gerbers, BOMs and assembly instructions in the same directory |

Use the guide for the matching board revision when preparing a fabrication order. The editable Fritzing designs are separate from the Gerber packages sent to a board manufacturer.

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
