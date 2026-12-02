# Termostato Rev C. Guía de puesta en marcha

D3/GPIO0 funciona tras repasar su soldadura. La pantalla se queda en D3 para RX
y D4 para TX. El proyecto DGUS ya tiene el efecto de pulsación en los siete
botones. Quedan la grabación del firmware con ajustes y temporizador, sus
pruebas en la placa y los indicadores de estado en DGUS.

## 1. Grabar el firmware del NodeMCU

Haz las pruebas con J20 desconectado de 230 V y el SHT41 conectado. La compilación
del 30 de noviembre está en `/tmp/thermostat-revc-settings-build`. Si sigue ahí
y quieres usar esa versión, puedes saltar el comando `compile`. Si cambiaste
el código desde entonces, recompila primero.

```bash
cd /home/ignacia/thermostat
ARDUINO_CLI=/home/ignacia/.local/opt/thermostat-arduino/arduino-cli
ARDUINO_CFG=/home/ignacia/.local/opt/thermostat-arduino/arduino-cli.yaml
THERMOSTAT_BUILD=/tmp/thermostat-revc-settings-build

"$ARDUINO_CLI" --config-file "$ARDUINO_CFG" compile \
  --fqbn esp8266:esp8266:nodemcuv2 \
  --build-path "$THERMOSTAT_BUILD" firmware/thermostat_rev_b

"$ARDUINO_CLI" --config-file "$ARDUINO_CFG" upload \
  --fqbn esp8266:esp8266:nodemcuv2 --port /dev/ttyUSB0 \
  --build-path "$THERMOSTAT_BUILD" --verify firmware/thermostat_rev_b
```

La configuración por defecto de esta compilación usa D3. Si el puerto cambia,
ajusta `--port`. Si Bash devuelve permiso denegado, vuelve a aplicar el ACL
al puerto que corresponda. Abre [la web](http://termostato.local/) y comprueba
que aparecen **Ajustes** y **Temporizador** y que hay una lectura del sensor.

## 2. Validar la web y la protección

Usa [el estado JSON](http://termostato.local/api/status) para contrastar la
cuenta atrás y las salidas. En la Rev C, RL1 es compresor, RL2 ventilador y
RL3 calefacción.

1. **Persistencia.** Guarda **6 min y 0,7 °C**, reinicia y verifica que vuelvan
   a aparecer. Restablece **5 min y 0,5 °C** para las siguientes pruebas.
   Los rangos son 5–30 min y ±0,1–3,0 °C.
2. **Temporizador.** Con el control encendido, programa **Apagar en 1 min**,
   cancélalo y comprueba que la orden desaparece. Vuelve a programarlo y deja
   que venza. Las tres salidas deben quedar apagadas. Con el control apagado,
   programa **Encender en 1 min**, confirma y espera. Al vencer se enciende
   el control y empieza una nueva espera de protección. El temporizador se
   cancela al reiniciar o al dar una orden manual de encendido o apagado.
3. **Ventilador.** Recién encendido el control, selecciona **VENT**. Verifica
   `outputs.fan=false` mientras `wait_seconds>0`, y `outputs.fan=true`
   al terminar si el sensor está bien. Apaga, comprueba el apagado inmediato,
   vuelve a encender y pide VENT otra vez. Debe esperar de nuevo aunque antes
   solo estuviera activo el ventilador.
4. **Inversión en AUTO.** En AUTO, pon la consigna aproximadamente 1 °C por
   debajo de la temperatura ambiente y espera a que arranque el compresor.
   Sube entonces la consigna aproximadamente 1 °C por encima del ambiente.
   El compresor debe apagarse enseguida y la calefacción debe esperar cinco
   minutos desde ese apagado. Cuando arranque el calor, repite al revés.
   Comprueba que ambas salidas térmicas nunca coincidan. El contador puede
   volver a subir justo al arrancar una salida. Para esta prueba, lo decisivo
   es que transcurra toda la espera desde el apagado anterior.

## 3. Añadir el estado persistente en DWIN DGUS

1. Abre `pantalla_rev_c/DWprj.hmi` y selecciona la página **00**.
2. Crea cinco PNG del mismo tamaño: `00_auto.png`, `01_calor.png`,
   `02_frio.png`, `03_vent.png` y `04_apagado.png`. Empieza con un
   indicador pequeño que quepa en un hueco libre. Si quieres que se ilumine
   la fila de botones, las cinco imágenes pueden ser variantes de esa misma
   fila, con solo un modo iluminado y ninguno en la variante APAGADO.
3. En AllTool, usa **ICL generation**. Importa los cinco PNG en ese orden y
   guarda la biblioteca como `40_modos.ICL`, si el ID 40 está libre. Ponla
   en `pantalla_rev_c/DWIN_SET`.
4. En **Icon Show → Variable Icon**, coloca el indicador en la página 00.
   Pon **VP (0x) `1004`**, **Icon Library `40`**, **V Min/Max `0/4`**
   e **Icon Min/Max `0/4`**. El firmware devuelve 0 AUTO, 1 CALOR, 2 FRÍO,
   3 VENT y 4 APAGADO. Las zonas táctiles ya envían sus códigos por
   `0x2000`. Si superpones el indicador sobre los botones, comprueba en la
   pantalla real que el efecto momentáneo de la página 01 siga viéndose.

## 4. Añadir las lecturas nuevas en DGUS

Si no caben cómodamente en la página 00, usa una página **02** de estado.
Importa su fondo en la biblioteca `32_fondo.ICL` después de 00 y 01.
Crea un botón que vaya a la 02 y otro que vuelva a la 00 con la función
de cambio de página local. La página 01 sigue proporcionando las imágenes
para `Button effect`.

| VP (0x) | Etiqueta sugerida | Control |
|---|---|---|
| `1008` | Protección configurada (min) | Data Variable, entero, 2 dígitos, 0 decimales |
| `1009` | Margen AUTO (± °C) | Data Variable, entero, 1 dígito entero y 1 decimal. El valor 5 se ve como 0,5 |
| `100A` | Temporizador | Variable Icon, valores e índices 0–2. Crea otro ICL, por ejemplo `41_timer.ICL` si está libre, con Inactivo, Apagar y Encender en ese orden |
| `100B` | Temporizador restante (min) | Data Variable, entero, 4 dígitos, 0 decimales. Redondeado hacia arriba. Inactivo muestra 0 |
| `1007` | Protección restante (s) | Data Variable opcional, entero, 4 dígitos, 0 decimales |

Estos controles muestran el estado. Los ajustes y el temporizador se editan
en la web. Si también quieres distinguir las salidas activas, usa **Bit Icon**
en `1003`: bit 0 compresor, bit 1 calefacción y bit 2 ventilador.
El modo indica la selección y puede seguir marcado durante la protección.

## 5. Generar, cargar y comprobar

1. Guarda y pulsa **Generate**. Parte de los archivos nuevos de
   `pantalla_rev_c/DWIN_SET`. La carpeta `carga_pantalla/DWIN_SET` del
   26 de noviembre contiene BIN e ICL anteriores al efecto de los siete
   botones. Si la usas para preparar la SD, actualízala con la versión final.
2. Copia a `DWIN_SET` en la raíz de la SD FAT32 los BIN generados
   (`13TouchFile.bin`, `14ShowFile.bin`, `22_Config.bin`), la biblioteca de
   fondos `32_fondo.ICL`, los ICL de modos y temporizador que hayas creado y
   el `T5LCFG.CFG` que ya funciona. Los PNG, XCF y HMI son archivos de edición.
3. Inserta la SD con la pantalla sin alimentación. Enciende, espera el final
   confirmado de la descarga, apaga, retira la SD y vuelve a arrancar.
4. Prueba los siete botones, los cinco estados y un cambio de modo desde la
   web. Comprueba que Protección y Margen muestran lo guardado, y que
   programar y cancelar el temporizador cambia tanto el icono como los minutos.
   Verifica que la pantalla arranca bien sin la tarjeta.

Antes de conectar 230 V, da por cerradas las pruebas de apagado, protección y
exclusión entre frío y calor. La puesta en marcha de la instalación de red
es una etapa aparte.

[Mapa de variables del firmware](../firmware/thermostat_rev_b/DWIN_DGUS_REV_B.md) ·
[Guía oficial DGUS II, sección 7.2](https://forums.dwin-global.com/wp-content/uploads/2023/10/T5L_DGUSII-Application-Development-Guide-2022331.pdf)
