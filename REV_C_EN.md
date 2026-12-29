# Rev C hardware

[English](REV_C_EN.md) · [Español](REV_C.md)

Rev C is an 84 × 84 mm board for the Amica NodeMCU (22.86 mm header spacing)
and the DMG48480F040_01WTCZ01 DWIN display. The screen mounts rotated 180°,
with its 50-pin, 0.5 mm FPC connected to J6 on the underside. The compact
v10 enclosure measures 89.6 × 89.6 × 29.15 mm externally.

| Connector | Function |
|---|---|
| J1 | Isolated 5 V DC input, +5V and GND, through the 1.1 A hold-current F1 PTC |
| J3 | SHT4x, 3V3, GND, SCL, SDA |
| J5 | Optional DS3231 RTC, 3V3, GND, SCL, SDA |
| J6 | DWIN FPC. Pins 1–2 +5 V, 3–5 GND, 49 TX2, 50 RX2 |
| J20 | Top to bottom on the relay side with the NodeMCU at the bottom. COMP (Eberle 4), VENT (3), CALOR (1), L (5). Eberle neutral 7 has no terminal on J20 |

D7/GPIO13 drives RL1 (COMP), D6/GPIO12 drives RL2 (VENT), and D8/GPIO15
drives RL3 (CALOR). F2 is specified as a T6.3A 250 V fuse in the design. Verify
the fitted components and their suitability for the actual Carrier loads
before commissioning. In the Eberle bench profile, a heating request can
energize all three relays.

The display flex passes over the mains area. The enclosure design calls for
a V-0 polycarbonate or polyester insulating barrier at least 0.4 mm thick
over that area and along the flex path. The design calls for trimming
mains-side lead protrusions under that barrier to at most 1.5 mm. Have a
qualified electrician inspect the barrier, wiring and protections before
energizing J20. Bench-test with J20 free and use a single supply at a time.

The editable design is `thermostat_rev_c.fzz`. Fabrication files, BOM and
assembly references are under [`pcbway/thermostat_rev_c/`](pcbway/thermostat_rev_c/).
Use the [PCBWay upload guide](pcbway/thermostat_rev_c/PARA_SUBIR_PCBWAY/LEEME.md)
to identify the Gerber ZIP, BOM, centroid files and assembly drawing. SMD
components go on the underside and through-hole components on the top.

The enclosure source and render assets are under [`carcasa/`](carcasa/).
The current v10 design can be reviewed in its [interactive 3D render](carcasa/render_v10.html),
[isometric view](carcasa/render_v10_iso.png), [exploded view](carcasa/render_v10_despiece.png),
[screen-side view](carcasa/render_v10_cara_pantalla.png) and
[rear view without the enclosure](carcasa/render_v10_trasera_sin_caja.png).
The v10 generator and dimension drawing are `build_carcasa_v10.py` and
`esquema_v10.svg`. STL exports in `carcasa/stl*` belong to separately
versioned enclosure iterations; read the matching `LEEME.md` before printing.
The [Spanish design notes](REV_C.md) contain detailed mechanical dimensions,
geometric checks and the fabrication checklist.
