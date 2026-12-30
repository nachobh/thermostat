# Thermostat web interface and API

[English](WEB_UI_EN.md) · [Español](WEB_UI.md)

Open the NodeMCU's IP address in a browser. The ESP8266 serves the UI at
`/` from `web_ui.h` and refreshes the status every three seconds. Use a
trusted local network and keep port 80 off the public Internet. The server
has no HTTP authentication.

| Operation | Request |
|---|---|
| Read status | `GET /api/status` |
| Set target temperature | `GET /temp?temp=22.5` (15–30 °C) |
| Turn on or off | `GET /power?on=true` or `on=false` |
| Select mode | `POST /api/mode` with `mode=auto\|heat\|cool\|fan` |
| Return the fan to automatic control | `GET /fan?fan=auto` |
| Request manual fan | `GET /fan?fan=true&confirm=true` |
| Save settings | `POST /api/settings` with `protection_minutes=5&margin_tenths=5` |
| Set or cancel timer | `POST /api/timer` with `action=on&minutes=30`, `action=off&minutes=30`, or `action=cancel` |

Send POST parameters as `application/x-www-form-urlencoded`. Forced
modes require `confirm=true` and a recent sensor reading. The web UI asks for confirmation before scheduling a turn-on.
The timer accepts 1–1440 minutes. Protection can be set to 5–30 minutes and the
AUTO margin to 0.1–3.0 °C. Both settings persist after a reboot. One-shot tasks are cleared by reboot.

Status includes `power_on`, `sensor_ok`, `room_temp`, `humidity`,
`setpoint`, `mode`, `wait_seconds`, `clock` and `outputs`. A stale
sensor reading sets `sensor_ok` to false and reports null temperature
and humidity. `mode` reports the request and `outputs` reports the
commanded relay states, which can differ during a protection wait.

## DWIN display

`POST /api/display/settings` accepts `clock_delay_minutes` and
`screen_off_minutes`, each from 0 to 1440. Zero disables that automatic
transition. When both are enabled, screen-off must be later than the clock
page. Defaults are one minute to show the clock and never to turn off the
backlight. Values persist in emulated EEPROM.

`POST /api/display` accepts `action=clock`, `home`, `off` or `on`. `clock` and
`home` switch directly to DWIN pages 02 and 00. `off` and `on` control the
backlight through DGUS system variables. DWIN's native touch wake is used in
standby: the first touch only restores the backlight, and the next touch event
returns to the main page. The API reports the requested state because the
backlight command has no UART acknowledgement from the panel.

## Firmware updates over Wi-Fi

Set a unique `OTA_PASSWORD` in local `Secrets.h` and upload once by USB if the current
build has OTA disabled. Check `ota_enabled` in `/api/status`. On the same trusted
LAN, select the network port for the thermostat in Arduino IDE and upload the
same Rev C build profile. Use the actual IP if mDNS discovery is unavailable
and keep USB accessible for recovery. OTA stops all relays and restarts the
protection wait after a failed transfer or reboot. Perform the first test with
J20 disconnected. OTA updates the NodeMCU firmware. The DWIN uses microSD.
See the [ESP8266 OTA documentation](https://arduino-esp8266.readthedocs.io/en/latest/ota_updates/readme.html).

## Scheduled tasks

Add up to eight one-shot power tasks in 1–1440 minutes. Adding a task or changing
power manually leaves the others queued. Delete one with `action=cancel&id=ID`,
or omit the ID to clear the queue. These tasks are stored in RAM. The weekly
schedule persists one power action per weekday and hour, using local time from
RTC or NTP. It waits for the next hour boundary after synchronization and
skips missed slots and the repeated autumn hour during continuous operation.
`GET /api/schedule` lists both schedules. `POST /api/schedule` takes `day`
(0 Sunday), `hour` (0–23) and `action` (0 remove, 1 off, 2 on).

## Seasonal AUTO modes

The web and `POST /api/mode` support `auto_heat` and `auto_cool`.
They use the configured setpoint and margin and allow just one direction of
thermal demand. The existing HEAT and COOL modes still request forced operation.
DWIN keys 0015 and 0016 select seasonal AUTO. VP 100F is 1 for AUTO heat, 2
for AUTO cool and 0 otherwise. VP 1004 still shows AUTO for both seasonal
modes. The AUTO preference survives power commands and reboots. Forced modes are cleared at power-off.

## Confirmed early start

When the configured protection exceeds five minutes, the web can request
an early start after the five-minute minimum. `POST /api/force-start` takes
`confirm=true`. It acts once on existing thermal demand with a valid sensor
and power enabled. It cannot start within the first five minutes or override OFF.
Optional DWIN page 10 enables the same confirmation after tapping the selected
AUTO, HEAT or COOL mode again. Enable `-DDWIN_FORCE_POPUP=1` only after installing page 10. Configure Confirm and
Cancel as VP 2000 keys 0034 and 0035 with auto-upload and no local page switch.
After 15 seconds the firmware returns to the main page.

## Temperature calibration

Rev C uses an I²C Sensirion SHT4x (SHT40 or SHT41 hardware), with a raw filtered
average in `raw_room_temp` and a corrected value in `room_temp`. The persistent
offset defaults to zero. Set −5.0 to +5.0 °C from the web or post `offset_tenths`
to `/api/calibration`. The correction affects the thermostat and display.
Put a reference thermometer at the same height alongside the sensor, away
from sunlight and electronics heat. Compare after readings settle with the
enclosure assembled. If the reference reads 19.0 °C and the raw average
is 21.1 °C under those conditions, enter −2.1 °C.

## Optional remote event logging

Set `EVENT_LOG_ENABLED` to 1 in the local Secrets.h together with
`EVENT_LOG_URL` (HTTPS), `EVENT_LOG_TOKEN` and `EVENT_LOG_CA` (trusted CA
PEM). See [receiver setup](../../tools/event_log/README.md).
The ESP8266 queues state changes, DWIN keys and scheduled power operations,
and sends them while all relays are off. The queue holds 48 events in RAM,
drops the oldest when full and reports the number dropped. Reboot clears it.
The log contains no Wi-Fi credentials, room readings or device identifier.
