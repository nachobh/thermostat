# Pantalla Rev C: primera interfaz DGUS

Modelo previsto: DWIN **DMG48480F040_01WTCZ01**, 480 × 480, DGUS II/T5L0.
El archivo `01_fondo.svg` es el original editable de la pantalla inicial.
`00_fondo.png` es la pagina inicial. `01_fondo.png` contiene los botones `+`
y `−` iluminados para la prueba local de `Pic_On`; se regenera con
`python3 generar_efecto_pulsacion.py`. La lista de tareas y la prueba estan en
[`PASOS_FINALES_CONFIGURACION_PANTALLA.md`](PASOS_FINALES_CONFIGURACION_PANTALLA.md).
Importar `00_fondo.png` como página inicial
en DGUS Tool; el fondo
deja huecos para las variables que actualiza el ESP8266.

## Estado

- Fondo y distribución preparados el 2026-11-26.
- La interfaz ya se cargó por SD y está montada en J6. Tras corregir la
  orientación del FPC, se ven hora, humedad y consigna enviadas por NodeMCU.
- El firmware normal del NodeMCU transmite los VP por UART2 a 115200 baudios.
  Las pulsaciones aún no cambian los valores: se investiga el retorno UART.

## Ajustes realizados antes de cargar la pantalla

1. El proyecto usa `01_fondo.png` como página **01**. DGUS arranca por defecto
   en la página **00**. En DGUS Tool, importar el mismo fondo como `00_fondo.png`,
   pasar a esa página los cinco datos y las siete zonas táctiles y retirar la
   página 01 si ya no se usa. Comprobar que la página visible tiene ID 00.
2. Los siete controles `Return Key Code` tienen VP `FE00` en
   `13TouchFile.bin`; cambiar el campo `Variable address (0x)` de **cada uno**
   a `2000`. Conservar sus códigos de tecla y activar la subida automática.
3. En los controles `Data Variable` de `0x1000`, `0x1002` y `0x1001`, poner
   `Decimal digits = 1`. Hora `0x1005` y minuto `0x1006` quedan en 0.
4. Generar con DGUS Tool una biblioteca de fondos `32_*.ICL` que incluya la
   imagen **00** y colocarla en `DWIN_SET`. El PNG suelto no sustituye al ICL.
5. Generar `T5LCFG.CFG` con la herramienta DGUS, con biblioteca de fondos 32
   (`CFG[0x08] = 0x20`), UART2 a 115200 baudios y orientación de imagen y
   táctil a 180 grados. Verificar `CFG[0x05]` antes de grabar. El archivo
   `22_Config.bin` vacío no sustituye a este CFG.
6. Guardar y **generar de nuevo** el proyecto; comprobar los archivos BIN,
   ICL y CFG finales antes de cargarlos.

El 2026-11-26 se generó `DWIN_SET/32_fondo.ICL` con una sola imagen 00.
Los siete controles táctiles compilados ya apuntan a VP `2000`; los datos
`1000`, `1002` y `1001` tienen un decimal. El CFG generado indica giro 180°,
subida automática, ICL 32 y 115200 baudios. En AllTool, `保存到CFG` modifica
un CFG existente; para crear uno nuevo se usa `新建CFG` (botón inferior).

El 2026-11-26 se corrigió el proyecto de 600×480 a **480×480** y se regeneró.
La validación posterior confirma siete zonas táctiles en página 00, todas
dentro de X=0..479/Y=0..479; menos=`0002`, más=`0001`, y las demás teclas
coinciden con el firmware. Los cinco controles de datos tienen los VP y
decimales previstos. Se preparó `carga_pantalla/DWIN_SET` con solo los cinco
archivos necesarios para cargar la interfaz; coincide byte a byte con los
archivos generados. Falta la prueba real en la pantalla.

En DGUS Tool V7.651, estas son dos operaciones aparte del botón `Generate`
del proyecto: en la pestaña `Welcome` aparecen los enlaces `ICL generation`
y `Config Generator`. Bajo Wine, el enlace `ICL generation` no abrió la
utilidad; se abrió directamente `TOOL/AllTool.exe` desde la distribución de
DGUS. Esta utilidad aparece como `DwinPCKits` y tiene la interfaz en chino:
`选择图片` (seleccionar imagen), `生成ICL` (generar ICL), pestaña superior
`CFG修改` (editar CFG). No usar un CFG genérico sin revisar los parámetros de
pantalla y táctil del modelo.

La guía oficial DGUS II indica que la imagen 0 se muestra al arrancar y que
los fondos se empaquetan en ICL. Véase la
[guía DGUS II](https://forums.dwin-global.com/wp-content/uploads/2023/06/T5L_DGUSII-Application-Development-Guide-2022331-1.pdf).

## Configuración del proyecto

1. Crear proyecto DGUS II para 480 × 480 y usar `00_fondo.png` como página 0.
2. Configurar UART2 a **115200, 8N1** y orientación **180°** para imagen y
   táctil. En la guía DWIN, la orientación ocupa los bits 1–0 del byte 0x05
   de CFG: `10` corresponde a 180°. Generar CFG con la herramienta y comprobar
   el valor real antes de cargarlo; no sustituir a ciegas un CFG de fábrica.
3. Activar **Automatic data upload** para las teclas `Return Key Code`.
4. No actualizar el kernel T5L de fábrica para esta primera prueba.

## Variables visibles

Los valores se muestran como enteros con un decimal, salvo hora y minuto.
El espacio de cada control debe caber en el rectángulo indicado; estos son
coordenadas sugeridas (x, y, ancho, alto) en píxeles de la página 480 × 480.

| VP | Dato | Región sugerida | Configuración |
|---|---|---|---|
| `0x1000` | Temperatura actual | `(48, 127, 310, 69)` | `int16` con signo, 1 decimal, fuente grande |
| `0x1002` | Consigna | `(143, 267, 174, 54)` | `int16` con signo, 1 decimal |
| `0x1001` | Humedad | `(32, 367, 120, 32)` | `int16` con signo, 1 decimal |
| `0x1005` | Hora | `(276, 367, 68, 32)` | entero sin decimales, 2 dígitos |
| `0x1006` | Minuto | `(365, 367, 68, 32)` | entero sin decimales, 2 dígitos |

El firmware también escribe `0x1003` (bits de estado), `0x1004` (modo) y
`0x1007` (segundos de antiarranque); quedan disponibles para indicadores de
una versión posterior. Si el sensor falla, `0x1000` recibe `-9999` y no se debe
interpretar como una temperatura real.

## Teclas táctiles

Cada zona es `Return Key Code`, VP **`0x2000`**, subida automática activada,
sin cambio de página. Usar el mismo valor hexadecimal que ya procesa el
firmware. El mapa completo está en
[`DWIN_DGUS_REV_B.md`](../firmware/thermostat_rev_b/DWIN_DGUS_REV_B.md).

| Zona `(x, y, ancho, alto)` | Tecla | Código |
|---|---|---|
| `(353, 22, 104, 45)` | ON/OFF | `0x0020` |
| `(28, 253, 82, 75)` | − 0,5 °C | `0x0002` |
| `(370, 253, 82, 75)` | + 0,5 °C | `0x0001` |
| `(28, 415, 99, 46)` | AUTO | `0x0010` |
| `(136, 415, 99, 46)` | CALOR | `0x0011` |
| `(244, 415, 99, 46)` | FRÍO | `0x0012` |
| `(352, 415, 100, 46)` | VENT | `0x0013` |

## Carga y comprobación

1. Copiar la carpeta `carga_pantalla/DWIN_SET` **entera** a la raíz de una
   tarjeta SD/SDHC FAT32, con tamaño de unidad de asignación 4 KiB. La ruta
   final debe ser `DWIN_SET/13TouchFile.bin`, `DWIN_SET/14ShowFile.bin`,
   `DWIN_SET/22_Config.bin`, `DWIN_SET/32_fondo.ICL` y
   `DWIN_SET/T5LCFG.CFG`; no copiar el proyecto editable ni el PNG.
2. Con el HDL662S **sin alimentación USB**, insertar la tarjeta en su ranura
   SD. Conectar el USB para alimentar la pantalla y esperar a que la pantalla
   azul indique `SD card process END!` o fin de descarga. No interrumpir
   mientras escribe. Desconectar USB, retirar tarjeta y volver a conectar USB.
   Comprobar la imagen inicial y que se muestra con la orientación prevista.
3. Programar la pantalla **antes de doblar el FPC y montarla en J6**. Probar a
   baja tensión, sin conductores en J20: primero encendido, después
   lecturas, botones `+`/`−`, `AUTO`, `CALOR`, `FRÍO`, `VENT` y ON/OFF.
4. Verificar en el navegador que la consigna y el estado cambian como se
   espera. Mantener la espera de 5 min del compresor durante la prueba.

La carga SD, el arranque con tarjeta y la retirada después de `END!` siguen
la [guía de DWIN](https://forums.dwin-global.com/wp-content/uploads/2023/06/T5L_DGUSII-Application-Development-Guide-2022331-1.pdf).

### Incidencia de la primera carga

La primera tarjeta mostró `SD CARD PROCESS... END!` pero todos los contadores
de ficheros quedaron en `000` y al reiniciar volvió la demo: no se había
cargado ningún archivo. En el ordenador tenía FAT32 con unidad de asignación
de **32 KiB**, incompatible con los **4 KiB** que exige DWIN. Se hizo una copia
de su único contenido (`DWIN_SET`), se reformateó la partición de la tarjeta
de 14,6 GB a FAT32 con unidad de 4096 bytes y se copiaron únicamente los cinco
archivos de `carga_pantalla/DWIN_SET`. Se verificaron byte a byte y se desmontó
la tarjeta. La siguiente carga debe mostrar contadores no nulos; si vuelve a
mostrar todos `000`, comprobar la detección de tarjeta y el nombre/ruta de
`DWIN_SET` antes de investigar los archivos del proyecto.

Después de repetir la carga, el usuario confirmó que la interfaz se instaló:
el fondo aparece y la placa HDL662S pita al tocar los siete botones. Queda
ajustar la posición de algunos textos y verificar el intercambio real de VP
por UART; el pitido solo confirma que el panel detecta contacto, no que la
zona o el código de tecla transmitido sean correctos.
Antes de montar el FPC en J6 de la PCB Rev C, revisar orientación/contactos y
hacer el primer encendido solo a 5 V, sin cableado en J20.

Primer encendido de la Rev C con la pantalla en J6 y NodeMCU alimentado por
USB: la pantalla quedó negra, mientras que el monitor serie del NodeMCU siguió
mostrando temperatura y humedad SHT40 válidas (aprox. 24,6 °C y 47,7 %).
La causa de la pantalla negra fue el FPC insertado al revés. Tras corregirlo,
la pantalla muestra hora, humedad y consigna actualizadas por el NodeMCU. El
usuario informa de que las teclas táctiles todavía no cambian la consigna ni
el modo. La ausencia de pitido en la Rev C **no diagnostica el táctil**: el
modelo saca el sonido por el pin 12 (SPK), que usa el adaptador HDL662S pero
que J6 deja sin conectar. Falta comprobar si la pantalla transmite las tramas
`0x83` por TX2 y si llegan a D3/GPIO0 a través de R18. No reprogramar el CFG
del panel táctil sin esa prueba: los bytes `CFG[0x20..0x21]` conservan el ajuste
de fábrica, y el táctil sí respondió en el adaptador HDL662S.
Una prueba adicional tocando toda la superficie no produjo cambios. Se añadió
al firmware un diagnóstico UART opcional (`DWIN_RX_DIAGNOSTIC=1`) que imprime
cada VP recibido y, cada cinco segundos, contadores de bytes, tramas completas
y longitudes inválidas. Compila correctamente. Si el contador de bytes no sube
al pulsar, comprobar continuidad de la ruta
J6 pin 49 → R18 → D3 y el contacto del FPC, siempre con la placa apagada.
El diagnóstico se grabó y verificó por USB. Durante una prueba pulsando `+`,
`−` y `ON/OFF`, el contador permaneció en **2 bytes, 0 tramas**; los dos bytes
ya estaban presentes antes de las pulsaciones. Esto confirma que el firmware
no recibió ninguna trama táctil, pero todavía no distingue entre ausencia de
salida TX2, contacto FPC/J6 defectuoso, R18/ruta abierta o un problema de
recepción de `SoftwareSerial` a 115200. El monitor también repitió `Sensor read
failed; using the last-minute average` tras esta grabación: revisar SHT40/I²C
al volver a encender, antes de cualquier prueba de salidas.
La alimentación de la pantalla en J6 comparte la red **5V** con el pin **VIN**
de U1; el SHT40 usa 3V3. Como la pantalla ya muestra datos que cambian, están
confirmados la alimentación y el sentido NodeMCU → RX2 de la UART. Sigue
pendiente comprobar el sentido TX2 → NodeMCU y la correspondencia táctil.

Fuentes: [modelo DWIN](https://www.mn.dwin-global.com/4-0-inch-intelligent-display-model-dmg48480f040_01wcommercial-grade-product/),
[guía DGUS II de DWIN](https://forums.dwin-global.com/wp-content/uploads/2021/12/T5L_DGUSII-Application-Development-Guide-V2.7.pdf),
[herramienta DGUS](https://www.gl.dwin-global.com/tool-page/).
