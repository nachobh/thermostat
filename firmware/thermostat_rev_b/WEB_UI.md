# Interfaz web del termostato

[English](WEB_UI_EN.md) · [Español](WEB_UI.md)

La página `/` la sirve el propio NodeMCU desde `web_ui.h` (flash/PROGMEM). No
necesita SPIFFS, CDN ni un segundo servidor. Se adapta a móvil y escritorio y
actualiza el estado cada tres segundos.

## Controles

- Consigna: botones ±0,5 °C y entrada de 15–30 °C.
- Encendido y apagado del termostato.
- Modos automático, calor forzado, frío forzado y solo ventilación. Calor, frío
  y ventilación manual requieren confirmación en la interfaz y `confirm=true`
  en la API. El compresor y la calefacción siguen sujetos al antiarranque.
- Ventilador manual activado o devuelto a control automático sin modificar el
  modo térmico.
- Lecturas de temperatura, humedad, hora, espera anticiclo y salidas reales.
- Pantalla DWIN: mostrar/ocultar el reloj, apagar/encender la retroiluminación
  y configurar sus tiempos de inactividad.

Las órdenes de la interfaz usan los endpoints existentes `/temp`, `/power` y
`/fan`, más `POST /api/mode`. Los endpoints antiguos `/hot`, `/cold`, `/heating`,
`/compressor` y `/auto` siguen disponibles.

## Estado JSON

`GET /api/status` devuelve, por ejemplo:

```json
{
  "power_on": true,
  "sensor_ok": true,
  "room_temp": 23.8,
  "humidity": 54.1,
  "setpoint": 21.0,
  "mode": "auto",
  "fan_forced": false,
  "wait_seconds": 0,
  "clock": "2026-11-26 16:18:25",
  "outputs": {"compressor": false, "heating": false, "fan": false}
}
```

Cuando no hay lectura reciente, `sensor_ok` es `false` y `room_temp` y
`humidity` son `null`. `mode` indica la **orden solicitada**, mientras que
`outputs` indica el estado real de los relés; durante el antiarranque pueden
diferir. `wait_seconds` indica el tiempo restante hasta poder activar una
carga térmica.

`POST /api/mode` acepta formulario `mode=auto|heat|cool|fan`. Los tres modos
forzados requieren además `confirm=true` y una lectura reciente del sensor.
`GET /fan?fan=auto` devuelve el ventilador a su control automático. Los
endpoints de control anteriores siguen aceptando sus parámetros originales.

La web y la API no tienen autenticación: usarlas solo en una red local de
confianza, sin publicar el puerto 80 en Internet.

## Ajustes y temporizador

- `POST /api/settings` acepta `protection_minutes` (5–30 minutos) y
  `margin_tenths` (1–30 décimas de grado). Ambos se conservan al reiniciar.
- `POST /api/timer` admite `action=on` o `action=off` con `minutes`
  (1–1440), y `action=cancel` para cancelar. La web pide confirmación
  al programar un encendido. El temporizador se borra al reiniciar o
  al eliminar la tarea.
- Los parámetros de estas peticiones POST se envían como
  `application/x-www-form-urlencoded`.

## Pantalla DWIN

`POST /api/display/settings` acepta `clock_delay_minutes` y
`screen_off_minutes`, ambos entre 0 y 1440. El valor 0 desactiva ese cambio
automático. Si ambos tiempos están activados, el apagado debe ser posterior al
cambio al reloj. Por defecto, el reloj aparece tras un minuto y la pantalla no
se apaga automáticamente. Los valores se guardan en la EEPROM emulada.

`POST /api/display` acepta `action=clock`, `home`, `off` o `on`. `clock` y
`home` cambian directamente a las páginas DWIN 02 y 00; `off` y `on` controlan
la retroiluminación mediante las variables de sistema DGUS. La pantalla en
reposo usa el despertar táctil nativo de DWIN: el primer toque solo enciende la
retroiluminación y el siguiente evento táctil vuelve a la página principal.
El firmware informa el estado solicitado, ya que el comando de retroiluminación
no confirma por UART que el panel lo haya aplicado.

## Actualizaciones por Wi-Fi

Define `OTA_PASSWORD` en el `Secrets.h` local y graba por USB una primera vez si
la versión instalada tiene OTA desactivada. Comprueba `ota_enabled` en
`/api/status`. Desde la misma red local de confianza, selecciona el puerto de
red del termostato en Arduino IDE y sube con el mismo perfil de compilación de
la Rev C. Usa la IP si falla mDNS y conserva acceso al USB para recuperación.
Al comenzar la actualización se apagan los relés. La espera se reinicia si la
transferencia falla o el equipo reinicia. Haz la primera prueba con J20 libre.
OTA actualiza el NodeMCU. La DWIN se actualiza por microSD.

## Tareas programadas

La web admite ocho tareas puntuales de encendido o apagado entre 1 y 1440
minutos. Añadir otra tarea o cambiar el encendido conserva la cola. Cancela
una con `action=cancel&id=ID` o todas si omites el ID. Se borran al reiniciar.
El horario semanal guarda en flash una acción por día y hora. Usa la hora local
del RTC o NTP, espera al siguiente cambio de hora tras sincronizar y omite las
horas no observadas y la hora repetida de otoño durante funcionamiento continuo.
`GET /api/schedule` lista ambas programaciones. `POST /api/schedule` acepta
`day` (0 domingo), `hour` (0–23) y `action` (0 borrar, 1 apagar, 2 encender).

## AUTO estacional

La web y `POST /api/mode` aceptan `auto_heat` y `auto_cool`.
Usan la consigna y el margen configurados y limitan la demanda a un solo sentido.
CALOR y FRÍO conservan la activación forzada. Las teclas DWIN 0015 y 0016 eligen
los AUTO estacionales. VP 100F vale 1 en AUTO calor, 2 en AUTO frío y 0 en
los demás casos. VP 1004 sigue mostrando AUTO en ambos modos.
La preferencia de AUTO se conserva al apagar y reiniciar. Los modos forzados se borran al apagar.

## Adelantar el arranque con confirmación

Cuando se han configurado más de cinco minutos, la web permite saltar el
tiempo adicional tras cumplir el mínimo de cinco minutos.
`POST /api/force-start` recibe `confirm=true`. Actúa una vez sobre la demanda
existente y exige sensor válido y termostato encendido.
La página DWIN 10 opcional ofrece la misma confirmación al pulsar otra vez
AUTO, CALOR o FRÍO ya seleccionado. Activa `-DDWIN_FORCE_POPUP=1` al compilar
solo después de cargar esa página. Usa VP 2000, teclas 0034 para confirmar y
0035 para cancelar, auto-upload y sin cambio de página local. Vuelve a inicio
automáticamente a los 15 segundos.

## Calibración de temperatura

La Rev C utiliza un Sensirion SHT4x por I²C (SHT40 o SHT41). `raw_room_temp`
indica la media filtrada y `room_temp` la temperatura corregida. La corrección
persistente empieza en cero y admite de −5,0 a +5,0 °C desde la web o con
`offset_tenths` en `POST /api/calibration`. Se aplica al control y a la pantalla.
Compara con un termómetro de referencia junto al sensor, a la misma altura,
sin sol directo ni calor de la electrónica. Espera a que se estabilicen con
la caja montada. Si la referencia da 19,0 °C y la media sin corregir 21,1 °C
en esas condiciones, ajusta −2,1 °C.

## Registro remoto opcional

En Secrets.h local configura `EVENT_LOG_ENABLED` a 1 junto con
`EVENT_LOG_URL` (HTTPS), `EVENT_LOG_TOKEN` y `EVENT_LOG_CA` (CA de
confianza en PEM). Consulta el [receptor](../../tools/event_log/README_es.md).
Se registran cambios de estado, teclas DWIN y acciones programadas. El envío
se hace con todos los relés apagados. La cola guarda 48 eventos en RAM,
descarta los más antiguos si se llena e informa de cuántos se perdieron.
Se borra al reiniciar. El contenido omite credenciales Wi-Fi, lecturas de
ambiente e identificadores del dispositivo.
