# NodeMCU firmware and DWIN protocol

[English](DWIN_DGUS_REV_B_EN.md) · [Español](DWIN_DGUS_REV_B.md)

The Arduino sketch in this directory serves Rev B and Rev C. Compile for
`esp8266:esp8266:nodemcuv2`. Copy `Secrets.h.example` to `Secrets.h` here,
then configure the Wi-Fi credentials locally. Keep `Secrets.h` out of Git.
The [web interface and API](WEB_UI_EN.md) are intended for a trusted LAN.

For the Rev C Eberle bench profile, use the following build command from the
repository root with Arduino CLI, the ESP8266 core and the sketch libraries
installed. Keep J20 free of mains and load wires during bench tests.

```sh
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 \
  --build-property 'compiler.cpp.extra_flags=-DDWIN_IDLE_PAGES=1 -DEBERLE_7007=1' \
  firmware/thermostat_rev_b
```

Upload over USB. Check `eberle_7007` in `GET /api/status`. Omitting
`EBERLE_7007` selects independent heating. `DWIN_IDLE_PAGES=1` enables
idle and slideshow pages.

The DWIN link runs at **115200 baud, 8N1**, using 3.3 V TTL UART.
On Rev B, J2 pins 1–4 are +5 V, GND, display TX and display RX. On Rev C,
use the [J6 FPC pinout](../../REV_C_EN.md) and 180° rotation in the display
configuration.

## Values sent to the display

The ESP8266 writes these values using command `0x82` every 500 ms.

| VP | Value | Format |
|---|---|---|
| 0x1000 | Room temperature | Signed 16-bit, tenths of °C, −9999 for unavailable |
| 0x1001 | Relative humidity | Signed 16-bit, tenths of a percent |
| 0x1002 | Setpoint | Signed 16-bit, tenths of °C |
| 0x1003 | Status | Bits 0 COMP, 1 CALOR, 2 VENT, 3 wait, 4 sensor fault, 5 OFF, 6 Wi-Fi |
| 0x1004 | Requested mode | 0 auto, 1 heat, 2 cool, 3 fan, 4 off |
| 0x1005–0x1006 | RTC hour and minute | 0–23 and 0–59 |
| 0x1007 | Protection time remaining | Seconds |
| 0x1008 | Configured protection time | 5–30 minutes |
| 0x1009 | AUTO temperature margin | 1–30 tenths of °C |
| 0x100A | Timer action | 0 inactive, 1 turn off, 2 turn on |
| 0x100B | Timer time remaining | Minutes, rounded up |
| 0x100C–0x100E | Day, month and year | Zero when the date is invalid |

## Touch controls

Use **Return Key Code** at VP **0x2000**, with **Data auto-uploading**
enabled. The display sends `5A A5 06 83 20 00 01 00 KK`.

| Code | Action |
|---|---|
| 0001 / 0002 | Increase / decrease setpoint by 0.5 °C |
| 0010 / 0011 / 0012 / 0013 | AUTO / HEAT / COOL / FAN |
| 0014 | Return the fan to automatic control |
| 0020 / 0021 / 0022 | Toggle power / turn on / turn off (Rev C) |
| 0030 / 0031 / 0032 / 0033 | Wake / start slideshow / register activity / show idle |

The thermal outputs remain subject to the configured protection delay.
See [display packaging](../../pantalla_rev_c/REV_C_DISPLAY_EN.md) for the
page and library layout.
