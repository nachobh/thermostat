# Termostato Rev C. Actualizar la pantalla DWIN

[English](REV_C_DISPLAY_EN.md) · [Español](GUIA_FINAL_REV_C.md)

La prueba 08 confirmó que la fuente ASCII y los tamaños pequeños funcionan con
la biblioteca de fondos 24 y la biblioteca de modos 28. Usa esos ID en esta
pantalla de 8 MiB. Los ID 32 y 40 se usaron en pruebas anteriores y pueden
sobrescribir la fuente.

1. Edita el proyecto DGUS y genera en `DWIN_SET`. Empaqueta los fondos 00 a 09
   como `24_fondo.ICL` y los cinco modos como `28_modos.ICL`.
2. Ejecuta `python3 pantalla_rev_c/preparar_sd.py` desde la raíz del repositorio.
   El script comprueba los ICL, el CFG y los controles de despertar y diapositivas.
   En el paquete, coloca el icono de modo detrás de los valores numéricos.
3. Copia únicamente la nueva carpeta DWIN_SET que imprime el script a la raíz
   de la microSD. Con `--solo-fondos` el paquete incluye solo los dos ICL.

El paquete habitual conserva la fuente ya instalada en la pantalla. Para
recuperarla a partir de una copia local usa `--fuente ruta/0_DWIN_ASC.HZK`.
Se conservan localmente las fotos originales y ensayos previos. Los apartados
históricos pueden mencionar rutas y bibliotecas anteriores. Para flashear,
sigue el procedimiento de arriba.

Antes de regenerar, conserva la página 00 con un Variable Icon en VP 1004
(biblioteca 28, valores e iconos 0 a 4), la tecla 0031 de diapositivas en
VP 2000, y la tecla 0030 de despertar en toda la pantalla en páginas 02 a 09.

## Notas históricas de puesta en marcha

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

## 6. Reposo, diapositivas y calendario

### Preparar las páginas

1. Añade `03_reposo.png` de **480 × 480**, negro, como fondo de la página
   **03**. Conserva los índices 00 (panel), 01 (efecto de pulsación) y 02
   (estado, si la usas). Si aún no tienes página 02, usa un fondo provisional
   para que el reposo quede en el índice 03 del ICL.
2. Pon los controles **Data Variable** en blanco RGB565 `FFFF` y dibuja los
   separadores `/` y `:` en el fondo. Usa estos VP en hexadecimal.

   | Campos | VP | Formato |
   |---|---|---|
   | Día, mes, año | `100C`, `100D`, `100E` | 2, 2 y 4 dígitos, 0 decimales |
   | Hora, minuto | `1005`, `1006` | 2 dígitos, 0 decimales |
   | Temperatura ambiente | `1000` | Tipo entero con signo, 1 decimal, igual que en 00 |

   Activa los ceros iniciales para fecha y hora. La fecha es local y procede
   del reloj que valida el NodeMCU mediante RTC o NTP. Si no tiene hora válida,
   día, mes y año valen cero. El valor de temperatura `-9999` en el VP
   indica que no hay una lectura reciente. Con un decimal se dibujará
   como `-999,9` si usas únicamente Data Variable.
3. En **03**, crea un único **Return Key Code** de pantalla completa
   (X 0, Y 0, 480 × 480, última coordenada 479 si el editor pide el extremo).
   Configura VP `2000`, **Int**, **Key value** `0030`,
   **Data auto-uploading** marcado, **No button effect** y
   **No page switching**. El NodeMCU recibe el toque y vuelve a 00.
4. Añade los fondos `04_diapositiva.png` y `05_diapositiva.png` a las
   páginas **04** y **05**. Pon el mismo control de despertar en ambas.
   Puedes añadir los mismos datos en vivo sobre las fotos. En la página 00,
   crea un botón **Diapositivas** con VP `2000`, tecla `0031` y los mismos
   ajustes de subida y cambio de página del paso 3. Alternará **04 ↔ 05**
   cada **10 s** y un toque volverá al panel.
5. Si quieres probar el reposo al instante, añade en 00 una tecla opcional
   `0033`. En botones que solo navegan entre 00 y 02, puedes usar `0032`
   en VP `2000` junto con el cambio de página local. Así ese toque cuenta
   para el minuto de inactividad. Tocar un área sin control táctil deja
   correr la cuenta. Las órdenes web también dejan correr esa cuenta.
6. Regenera `32_fondo.ICL` verificando la correspondencia página–imagen
   del 00 al 05. Pulsa **Generate** y aplica el paso 5 de carga por SD.

### Activar y comprobar en el NodeMCU

Una vez cargadas las páginas, vuelve a compilar con los comandos del paso 1.
En `compile`, añade `--build-property 'compiler.cpp.extra_flags=-DDWIN_IDLE_PAGES=1'`
y usa `/tmp/thermostat-revc-idle-build` como ruta de compilación y de grabación.
El firmware con esa opción cambia a **03** tras **60 s** sin teclas, o entra
en **04** al pulsar Diapositivas. El fondo negro conserva el reloj, la fecha
y la temperatura visibles. La retroiluminación conserva su ajuste actual.

Prueba el despertar desde 03, 04 y 05. Toca sobre el lugar donde estaría
ON/OFF en 00 y comprueba que la primera pulsación solo vuelve al panel.
Comprueba también que el modo y la consigna se mantienen al pasar por reposo
y que los botones del panel siguen funcionando después.

### Fecha en pantalla y programación semanal

Para mostrar la fecha en cualquier página, copia los tres campos de fecha
descritos arriba. Para mostrar el temporizador que ya existe, copia
`100A` y `100B` del paso 4.

Un calendario de horarios semanales requiere lógica adicional en el NodeMCU.
El temporizador actual ejecuta una sola orden relativa, por ejemplo apagar
en 20 minutos. Para una primera versión semanal, crea una página aparte
con siete selectores de día, campos de hora y minuto, una acción
**Encender/Apagar** y botones **Guardar** y **Cancelar**. DGUS puede enviar
esas pulsaciones con **Return Key Code**. Se reservarían códigos propios
para los selectores y un bloque de VP de lectura para los días, hora,
minuto, acción y próxima ejecución. El firmware mantendría un borrador
y devolvería a la pantalla los valores aceptados.

Implementa primero la agenda en el NodeMCU. Debe validar el borrador,
guardarlo en flash, ejecutar con fecha y hora local válidas y marcar cada
ocurrencia para que solo se ejecute una vez, incluso si se repite una hora
por el cambio de horario. El encendido programado debe pasar por la misma
protección que el manual. Después enlaza los controles DGUS a ese mapa.

[Guía oficial DGUS II sobre cambio de página e Image Animation](https://forums.dwin-global.com/wp-content/uploads/2023/06/T5L_DGUSII-Application-Development-Guide-2022331-1.pdf#page=110)

## Actualizar los fondos conservando los controles de la prueba 06

Regenera en `pantalla_rev_c/DWIN_SET` las bibliotecas de imágenes de 480 × 480.
Usa `32_fondo.ICL` para los fondos 00 a 09 por orden y `40_modos.ICL` para
AUTO, CALOR, FRÍO, VENT y APAGADO. El modo dibuja una imagen de pantalla completa.
Mantén la misma posición para las etiquetas y botones en los dos juegos.

Ejecuta `python3 ~/thermostat/pantalla_rev_c/preparar_sd.py` y copia la carpeta
DWIN_SET que imprime a la raíz de la tarjeta en lugar de la anterior. Comprueba
manualmente el orden de las imágenes. El script conserva los BIN y CFG de la
prueba 06, por lo que tampoco incorpora nuevas ediciones de controles de DGUS.
Para volver al proyecto editable, comprueba antes que la página 00 contiene
una sola Variable Icon en 1004 detrás de los valores, y Return Key Code 0031
en VP 2000 para el botón de fotos. En 02 verifica la temperatura en 1000.
Consulta los tamaños en `reparacion_dgus/06_desde_34/LEEME.md`.

Con DWIN_IDLE_PAGES=1, el firmware pide 02 tras 60 segundos de inactividad en 00.
La tecla 0031 inicia el ciclo 03 a 09 cada 10 segundos. En 02 a 09 usa la
tecla 0030 en toda la pantalla. La primera pulsación en reposo solo despierta.
En /api/status, dwin_page_requested indica la página solicitada sin confirmar
su representación. dwin_rx_bytes incluye respuestas automáticas. Para comprobar
pulsaciones usa dwin_key_frames y dwin_last_key (decimal). ON/OFF vale 32,
+ y − valen 1 y 2, AUTO a VENT valen 16 a 19, despertar vale 48 y fotos 49.

## Fecha y confirmación de arranque en DGUS

En la página 02 usa tres controles Data Variable Display con fuente 0 y
sin decimales. El año (VP 100E) usa **4 enteros** a tamaño 32 en X 13, Y 54.
Mes (100D) y día (100C) usan dos enteros cada uno. Conserva las barras impresas
en el PNG. El empaquetador ajusta el control de año en la salida si el
proyecto conserva el de dos cifras. Regenera `24_fondo.ICL` si has editado
`02_fondo.png`. No hace falta reinstalar la fuente.

Para el diálogo opcional añade una página 10 al ICL 24. Mantén las
diapositivas en 03–09. Añade dos Return Key Code con subida automática
en VP 2000, tecla 0034 para confirmar y 0035 para cancelar. Desactiva el
cambio de página local. Carga la pantalla antes de compilar el NodeMCU
con `-DDWIN_FORCE_POPUP=1`. Desde la web ya está disponible la misma
confirmación sin cambios en la DWIN. La espera mínima sigue siendo de 5 min.
