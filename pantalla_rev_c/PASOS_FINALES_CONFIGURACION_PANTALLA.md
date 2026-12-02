# Pasos finales de configuracion de la pantalla Rev C

Pantalla DWIN DMG48480F040_01WTCZ01, 480 × 480, DGUS II; proyecto editable
`DWprj.hmi` en esta carpeta. La placa y la pantalla se prueban a 5 V por USB,
sin conexion de 230 V en J20. El estado detallado de la primera carga esta en
[`LEEME.md`](LEEME.md).

## 1. Comprobar el tactil dentro de la propia pantalla

La imagen principal es la pagina 00. `01_fondo.png` es una segunda imagen con
los botones `+` y `−` resaltados. Se genera con
`python3 generar_efecto_pulsacion.py`; `00_fondo.png` no se modifica.

1. Abrir `DWprj.hmi` en DGUS Tool y anadir `01_fondo.png` como **imagen 01**,
   conservando la pagina 00 y sus controles. Si DGUS ya muestra una imagen 01,
   sustituir solo su imagen por este PNG.
2. En la pagina 00, seleccionar el control `Return Key Code` de `+` (codigo
   `0001`, VP `2000`) y poner `Button effect` / `Pic_On` en **01**. Dejar
   `Page switching` en **sin cambio** (`FF00`/`FFFF`, segun lo muestre DGUS).
3. Repetirlo con `−` (codigo `0002`, VP `2000`). No alterar los otros cinco
   botones ni el ajuste `Data auto-uploading`.
4. Guardar y pulsar `Generate`. Confirmar que `13TouchFile.bin` contiene el
   efecto de pagina 01 solo para esos dos controles. La generacion de BIN no
   empaqueta los PNG: con DwinPCKits/AllTool, generar de nuevo `32_fondo.ICL`
   con **las imagenes 00 y 01** en ese orden. Conservar el `T5LCFG.CFG` ya
   probado: biblioteca 32, UART2 115200 y giro de imagen/tactil 180°.
5. Copiar los BIN generados y el ICL nuevo a `carga_pantalla/DWIN_SET`, junto
   al CFG vigente. Cargar esta carpeta por SD FAT32 con clusters de 4 KiB,
   esperar `SD CARD PROCESS... END!`, desconectar USB, sacar la SD y volver a
   conectar. No interpretar `END!` como exito si los contadores siguen en 000.
6. Pulsar `+` y `−` y mirar si cada uno cambia de aspecto **mientras se toca**.
   Hacer primero esta prueba en el HDL662S y despues en J6. En el HDL662S
   tambien puede sonar el pitido; J6 no conecta el pin SPK, por lo que la
   ausencia de pitido ahi no es una averia.

**Interpretacion:** si el efecto aparece en el HDL662S pero no en J6, revisar
orientacion y contacto del FPC/J6. Si aparece en ambos pero no cambia la
consigna, el tactil detecta la pulsacion y el problema sigue en el retorno
UART2 → NodeMCU. Si no aparece en ninguno, revisar la zona, el `Pic_On` y
que el ICL nuevo se haya cargado antes de tocar el CFG tactil de fabrica.

**Resultado comunicado el 2026-11-28:** la pantalla si muestra el efecto al
pulsar; la deteccion tactil local funciona. El `13TouchFile.bin` generado
asigna `Pic_On=0001` a `−` y `+`, ambos con VP `2000` y codigos `0002`/`0001`.
El `T5LCFG.CFG` del proyecto tiene `CFG[0x05]=0x3A`: subida automatica
activada (bit 4) y giro 180° (bits 1:0). Sigue sin demostrarse que TX2 emita
tramas ni que estas lleguen al NodeMCU. El SHT41 esta desconectado durante
esta prueba por un conector provisional; sus errores no diagnostican la UART.

## 2. Resolver el retorno UART

El firmware de diagnostico recibio **2 bytes, 0 tramas** tras tocar `+`, `−`
y ON/OFF. La pantalla si recibe datos del NodeMCU, por lo que solo falta
aislar la direccion pantalla TX2 → J6 pin 49 → R18 → D3/GPIO0. Comprobar:

1. Contactos del FPC, orientacion y continuidad con la placa apagada.
2. Tramas `5A A5 ... 83 20 00 ...` en TX2 con un adaptador UART compatible o
   instrumento apropiado, alimentando solo a 5 V. No conectar dos transmisores
   al mismo hilo a la vez.
3. Si TX2 transmite, probar recepcion en D3 y la viabilidad de
   `SoftwareSerial` a 115200. Si no transmite, revisar `Data auto-uploading`,
   la zona y el codigo de las teclas, el CFG y la salida TX2 del modulo.
4. Restaurar el firmware normal al terminar el diagnostico y verificar que
   un toque modifica la consigna y que el cambio aparece en la web.

**Prueba del 2026-11-28:** se grabo el firmware normal con
`DWIN_RX_DIAGNOSTIC=1` y se pulso `+`/`−` repetidamente. El contador quedo
en `2 bytes, 0 tramas`, sin variar. Despues se grabo
[`dwin_rx_edge_probe.ino`](../firmware/diagnostics/dwin_rx_edge_probe/dwin_rx_edge_probe.ino),
que cuenta directamente los flancos de bajada en D3/GPIO0, sin
`SoftwareSerial`. En reposo y durante las pulsaciones marco siempre
`GPIO0 level=1 falling_edges=2`; esos dos flancos ya estaban presentes antes
de tocar. Por tanto, **no se detecta actividad de TX2 en D3**; la velocidad
de `SoftwareSerial` no explica por si sola esta observacion. Se restauro y
verifico el firmware normal al terminar. Los avisos de lectura SHT41 se deben
al sensor desconectado para esta prueba.

**Siguiente aislamiento fisico:** con USB desconectado y J20 sin 230 V,
comprobar continuidad D3 ↔ pad de R18 del lado NodeMCU (≈0 Ω), pad de R18
del lado pantalla ↔ pin 49 de J6 (≈0 Ω) y D3 ↔ pin 49 de J6 (≈1 kΩ). Medir
con puntas finas para no puentear pines contiguos. Si estas rutas son buenas,
reinsertar el FPC y medir si TX2 realmente conmuta en el lado de pantalla
de R18 con un analizador logico o un receptor UART TTL de 3,3 V. La hoja de
datos DWIN identifica pin 49 como TX2 y pin 50 como RX2. Si hay tramas en el
lado de pantalla de R18 pero no en D3, revisar R18/soldaduras/traza. Si
tampoco las hay alli, revisar contacto del FPC pin 49 y salida TX2 del modulo.

El usuario midio aproximadamente **1 kΩ entre D3 y el penultimo contacto
de J6**, coherente con la ruta prevista a traves de R18. Esta medicion
confirma la pista de la PCB hasta el contacto del conector, pero no confirma
que el contacto pin 49 toque el FPC ni que TX2 de la pantalla emita. La
captura DGUS muestra `Data auto-uploading` marcado, `VP=2000` tipo `Int` y
tecla `0001` para `+`; coincide con `13TouchFile.bin`. El CFG guardado tiene
`CFG[0x05]=0x3A`, cuyo bit 4 activa la subida automatica. Queda comprobar
que el CFG cargado en la pantalla es ese y probar TX2 fuera de la PCB, por
ejemplo con el adaptador HDL662S y su UART USB a 115200 baudios.

**Prueba directa con HDL662S, 2026-11-28:** con la pantalla fuera de J6 y
conectada al HDL662S, su USB-UART XR21V1410 envio repetidamente tramas
completas a 115200 8N1. Para `+` se recibio
`5A A5 06 83 20 00 01 00 01`; para `−`,
`5A A5 06 83 20 00 01 00 02`. Tambien aparecieron ON/OFF y modos.
Quedan confirmados el tactil, el control Return Key Code, el VP, la subida
automatica, el formato de trama y la salida TX2 **en el adaptador**. La
ausencia de flancos en D3 cuando la pantalla estaba en J6 apunta a contacto
FPC/J6, tramo R18 ↔ D3 bajo montaje real o contacto del NodeMCU en su zocalo.
Reinsertar el FPC con la placa sin alimentacion y repetir la prueba. Si sigue
sin llegar, medir TX2 en el lado pantalla de R18 o verificar contacto FPC
pin 49; no cambiar el mapa de VP ni bajar baudios antes de aislar ese tramo.

**Prueba adicional de localizacion del pin:** la variante `nodemcuv2` del
core ESP8266 define `D3=GPIO0`, como usa el firmware, y el proyecto Rev C
conecta J6 TX2 a D3 mediante R18. Con la pantalla de nuevo en J6 se grabo
temporalmente [`dwin_pin_scan.ino`](../firmware/diagnostics/dwin_pin_scan/dwin_pin_scan.ino),
que cuenta flancos en D3/GPIO0, D4/GPIO2 y D5/GPIO14, y muestrea D0/GPIO16.
Tras pulsar `+` y `−`, los contadores siguieron invariables:
`D3=2`, `D4=0`, `D5=0`, `D0=0`; D3 ya marcaba 2 antes de tocar. I²C, las
salidas de rele y el UART USB se excluyeron para no alterar sus funciones.
La prueba de D0 es menos sensible que las interrupciones de los otros pines.
El firmware normal se restauro y verifico despues. El baud tampoco explica
la ausencia de flancos: la salida de la pantalla se decodifico directamente
en el HDL662S a **115200 baudios**. Sigue pendiente medir senal en el pad de
R18 del lado pantalla con FPC montado, para diferenciar contacto FPC/J6 de
R18/zocalo/NodeMCU.

**Escaneo ampliado de pines, 2026-11-28:** a peticion del usuario se
desconectaron RTC y sensor, dejando solo la pantalla. Se grabo temporalmente
[`dwin_all_pins_scan.ino`](../firmware/diagnostics/dwin_all_pins_scan/dwin_all_pins_scan.ino),
que detiene el UART USB durante la captura para incluir tambien TX/GPIO1 y
RX/GPIO3. Cuenta flancos en D1–D8, TX y RX, muestrea D0/GPIO16 y registra
el rango ADC de A0. No se inspeccionan alimentacion, reset ni pines del bus
flash, que no son entradas de usuario para este fin. La primera captura fue
invalida porque nadie pulso; se repitio con 10 s de reposo y 90 s de ventana
activa, y el usuario confirmo que pulso `+`/`−` dentro de esta. Resultado:
**0 flancos en todos los pines digitales durante la ventana activa**. A0
vario solo de 8–13 en reposo a 7–15 durante la prueba, sin patron que indique
UART. D0 se mide por muestreo, por lo que es menos concluyente que los pines
con interrupcion. El firmware normal se restauro y verifico de nuevo.

**Repeticion con los siete controles:** se inicio otra captura de 10 s en
reposo y 90 s activa; el usuario confirmo que pulso `+`, `−`, ON/OFF, AUTO,
CALOR, FRIO y VENT dentro de la fase activa. Todos los contadores D1–D8,
TX y RX permanecieron en 0 flancos; D0 permanecio en 0 cambios muestreados.
A0 paso de 8–15 a 7–15, sin variacion significativa. Esta captura tampoco
detecta ninguna senal de los botones en los pines de usuario del NodeMCU.
El ESP8266 expone 17 numeros GPIO (0–16), pero GPIO6–GPIO11 estan ocupados
por su memoria flash; D0–D8 y TX/RX son los 11 GPIO de usuario restantes,
todos incluidos en la prueba. Las siete teclas DGUS comparten TX2 y VP
`0x2000`, por lo que deberian aparecer todas en D3, con distintos codigos.
Se restauro y verifico de nuevo el firmware normal tras esta repeticion.

## 3. Terminar la interfaz

- Ajustar textos de temperatura, humedad, hora y consigna que aun estan
  desalineados. Para hora/minuto, fijar dos digitos enteros y mostrar ceros
  iniciales en DGUS; verificar `00:05` y `09:07` en la pantalla real.
- Anadir efecto de pulsacion `Pic_On` a los otros cinco botones una vez
  validado `+`/`−`. Es una respuesta local instantanea, independiente de la
  UART.
- Marcar permanentemente el modo solicitado con `Variable Icon` sobre
  `VP_MODE=0x1004`: 0 AUTO, 1 CALOR, 2 FRIO, 3 VENT, 4 OFF. Preparar cinco
  estados graficos y comprobar cada valor mediante web y tactil.
- Mostrar por separado la salida realmente encendida. `VP_STATUS=0x1003`
  usa bits 0 compresor, 1 calefaccion y 2 ventilador. El modo solicitado
  puede permanecer marcado mientras la salida espera el antiarranque.
  `VP_WAIT_S=0x1007` cuenta el intervalo de proteccion, pero por si solo no
  demuestra que exista una orden pendiente; combinarlo con modo y salida, o
  anadir un VP especifico para indicar espera real.
- Si se quieren animaciones continuas, usar `Animation Icon` con VP dedicadas
  que reflejen salidas reales; validar primero el comportamiento estatico.

## 4. Generar y probar la version definitiva

1. Guardar el proyecto, generar los BIN y rehacer el ICL cada vez que cambie
   un PNG o una biblioteca de iconos. Comprobar que `carga_pantalla/DWIN_SET`
   contiene los archivos finales que realmente se van a grabar.
2. Cargar por SD; verificar imagen, giro, valores, tactil, web, estados y
   reinicio sin SD.
3. Conservar copia de la version validada de `DWprj.hmi`, los PNG y
   `DWIN_SET`. Anotar la fecha y el resultado de la prueba en `LEEME.md`.

Referencias: [guia oficial DGUS II](https://forums.dwin-global.com/wp-content/uploads/2023/06/T5L_DGUSII-Application-Development-Guide-2022331-1.pdf),
[`DWIN_DGUS_REV_B.md`](../firmware/thermostat_rev_b/DWIN_DGUS_REV_B.md).
